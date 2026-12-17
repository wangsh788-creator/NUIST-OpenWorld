// Ground-truth displacement on a straight, paved 204 m campus street.
// Exercise the shipping UpdateCamera, its obstacle filters and real driving
// substeps. Only the old no-obstruction smoothing formula is a local control.
{
    const nl::V begin{-2565.32, 317.63}, end{-2591.52, 115.47};
    const nl::V axis = (end - begin).unit();
    for (int rate : {30, 60, 90, 144})
        for (bool boost : {false, true}) {
            Start(true);
            EnableFreedom();
            FreeWarp({begin + axis * 12.0, 0.055, axis.yaw()}, 0);
            if (!expectResult(!Flight.flying && Sim->driving == 0, TEXT("chase route acquired")))
                continue;
            const double dt = 1.0 / rate;
            bFirst = false;
            bViewSet = false;
            ViewIdle = 10.0;
            ViewPitch = -0.173;
            ViewYaw = axis.yaw();
            auto& car = Sim->cars[0];
            car.speed = boost ? 39.0 * 1.82 : 39.0;
            car.vel = axis * car.speed;
            nl::Commands cmd;
            cmd.throttle = 1.0;
            cmd.sprint = boost;
            UpdateCamera(dt);
            const nl::V start = car.pose.p;
            double largest = 0.0;
            int oldCuts = 0, newCuts = 0, steps = 0;
            auto legacy = SmoothEye;
            const auto arm = SmoothEye - FNLScene::World(car.pose);
            while ((car.pose.p - start).dot(axis) < 165.0 && steps < 5 * rate) {
                const auto old = car.pose;
                const auto prev = SmoothEye;
                frame(dt, cmd);
                UpdateCamera(dt);
                ++steps;
                const auto now = FNLScene::World(car.pose);
                const auto jump = (SmoothEye - prev) - (now - FNLScene::World(old));
                const double error = jump.Size2D() * 0.01;
                largest = std::max(largest, error);
                if (error > 0.125)
                    ++newCuts;
                if (FVector::DistSquared(legacy, now + arm) >= 350.0 * 350.0) {
                    legacy = now + arm;
                    ++oldCuts;
                } else
                    legacy = FMath::Lerp(legacy, now + arm, 1.0 - std::exp(-dt * 15.8));
            }
            const double dist = (car.pose.p - start).dot(axis);
            UE_LOG(LogTemp, Display,
                   TEXT("N219 CHASE hz=%d boost=%d distance=%.3f frames=%d control=%d jumps=%d residual=%.6f"),
                   rate, int(boost), dist, steps, oldCuts, newCuts, largest);
            expectResult(dist >= 165.0 && newCuts == 0 && largest < 0.025,
                         TEXT("smooth high-speed translation on campus"));
            if (rate == 60 || boost)
                expectResult(oldCuts > 0, TEXT("original world spring reproduced"));
            bFirst = true;
            UpdateCamera(dt);
            expectResult(ChaseVehicle == -1, TEXT("first person clears chase"));
            bFirst = false;
            UpdateCamera(dt);
            expectResult(ChaseVehicle == 0 && (SmoothEye - FNLScene::World(car.pose)).Size2D() > 475.0,
                         TEXT("fresh third person boom"));
        }
    // Named NPCs are kept outside the moving crowd pool. Check a live
    // approach to the three waiting at the south plaza, then stop.
    {
        Start(true);
        EnableFreedom();
        const auto friendAt = ContactActor(1, false);
        const nl::V goal{friendAt.x, friendAt.z};
        FreeWarp({goal + nl::V{0.0, 10.0}, 0.055, 0.0}, 0);
        auto& vehicle = Sim->cars[0];
        vehicle.speed = 18.0;
        vehicle.vel = {0.0, -18.0};
        bool airborne = false;
        for (int i = 0; i < 38; ++i) {
            frame(1.0 / 60.0);
            for (int j = 0; j < 3; ++j)
                if (const auto* a = Displaced(j))
                    airborne |= a->lift > 0.32;
        }
        expectResult(airborne, TEXT("story actor receives moving vehicle contact"));
        if (Sim->driving >= 0) {
            vehicle.speed = 0.0;
            vehicle.vel = {};
        }
        for (int i = 0; i < 162; ++i)
            frame(1.0 / 60.0);
        expectResult(!Roadside.empty() && std::none_of(Roadside.begin(), Roadside.end(),
                                                       [](const auto& a) { return a.reaction.active; }),
                     TEXT("named actors stand up"));
        // A parked car is part of the save. Temporary actor poses are not.
        // Exercise the first walking frame after the actor list has reset.
        vehicle.pose = {goal, friendAt.h, 0.0};
        vehicle.sunk = false;
        Sim->driving = -1;
        Sim->player = {goal + nl::V{4.0, 0.0}, friendAt.h, 0.0};
        Roadside.clear();
        frame(1.0 / 60.0);
        const auto* clear = Displaced(1);
        if (expectResult(clear && !nl::people::cast(vehicle, vehicle.pose, vehicle.pose, clear->kind,
                                                    clear->pose, clear->pose)
                                       .hit(),
                         TEXT("parked car avoids meeting spot on restore"))) {
            const auto at = clear->pose.p;
            for (int i = 0; i < 20; ++i)
                frame(1.0 / 60.0);
            const auto* waiting = Displaced(1);
            expectResult(waiting && (waiting->pose.p - at).len() < 0.65 &&
                             !nl::people::cast(vehicle, vehicle.pose, vehicle.pose, waiting->kind,
                                               waiting->pose, waiting->pose)
                                  .hit(),
                         TEXT("occupied meeting spot stays clear"));
        }
    }
    for (const TCHAR* name : {TEXT("crossinglaunch"), TEXT("crossingpeak"), TEXT("crossingdown"),
                              TEXT("crossingup"), TEXT("crossingbrush"), TEXT("crossingrider")}) {
        SetTestShot(name);
        auto found = std::find_if(Life->actors.begin(), Life->actors.end(),
                                  [](const auto& actor) { return actor.id == 3401; });
        if (!expectResult(found != Life->actors.end() && Sim->driving == 0, TEXT("person contact setup")))
            continue;
        const auto& a = *found;
        const bool down = Scenario == TEXT("crossingdown"), up = Scenario == TEXT("crossingup"),
                   brush = Scenario == TEXT("crossingbrush");
        expectResult(up      ? (!a.reaction.active && a.stumble == 0.0)
                     : down  ? (a.reaction.active && !a.reaction.airborne && a.tumble > 0.65)
                     : brush ? (a.stumble > 0.3 && a.tumble == 0.0 && a.lift == 0.0)
                             : (a.reaction.active && a.reaction.airborne && a.lift > 0.32),
                     TEXT("person reaction phase"));
        UpdateVisuals(0.016);
        UpdateCamera(0.016);
        expectResult(!Scene.Camera->GetActorLocation().ContainsNaN(), TEXT("vehicle encounter camera"));
    }
    Start(true);
}
