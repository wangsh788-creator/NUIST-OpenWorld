// Fixed, unobstructed approaches on the actual street mesh. Only scenario
// inputs are injected. Every contact, camera response and particle is live.
bool ANingliuMode::BeginImpact(int Vehicle, nl::ImpactKind Kind, int Sample, double Lead, double Sweep) {
    if (!bTest || Vehicle < -1 || Vehicle > 2 || Sample < 0 || Sample >= 4 || int(Kind) < 1 || int(Kind) > 5)
        return false;

    struct FPatch {
        nl::V point, normal;
    };

    constexpr FPatch sites[5][4] = {{{{-1579.385484, 258.357570}, {-0.136572, 0.990630}},
                                     {{-1482.487742, 225.826716}, {-0.136572, 0.990630}},
                                     {{-1560.858186, 303.217379}, {-0.136572, 0.990630}},
                                     {{-1467.610452, 244.348591}, {-0.136572, 0.990630}}},
                                    {{{-1578.304379, 291.074017}, {-0.136572, 0.990630}},
                                     {{-1576.104306, 302.544019}, {-0.136572, 0.990630}},
                                     {{-1609.704281, 277.884015}, {-0.136572, 0.990630}},
                                     {{-1615.154355, 250.544019}, {-0.136572, 0.990630}}},
                                    {{{-1644.019958, 269.380005}, {0.166179, 0.986096}},
                                     {{-1657.260010, 273.020004}, {0.165853, 0.986150}},
                                     {{-1684.715027, 277.259995}, {0.165950, 0.986134}},
                                     {{-1690.834961, 232.239998}, {0.166125, 0.986105}}},
                                    {{{-1536.250000, 141.764999}, {0.189710, 0.981840}},
                                     {{-1565.510010, 62.979998}, {0.135378, 0.990794}},
                                     {{-1580.585022, 141.205002}, {-0.981513, 0.191395}},
                                     {{-1309.250000, 183.864998}, {0.120840, 0.992672}}},
                                    {{{-1533.991620, 414.075859}, {-0.042438, 0.999099}},
                                     {{-1511.861620, 415.015859}, {-0.042438, 0.999099}},
                                     {{-1552.781108, 416.021442}, {0.297384, 0.954758}},
                                     {{-1488.519074, 415.019637}, {0.037987, 0.999278}}}};
    const auto& site = sites[int(Kind) - 1][Sample];
    const nl::V n = site.normal.unit();
    const auto angle = nl::turn((n * -1.0).yaw() + Sweep);
    const auto direction = nl::front(angle);
    const double distance = Vehicle < 0 ? 0.287 : Sim->cars[Vehicle].halfLength();
    const double width = Vehicle < 0 ? 0.287 : Sim->cars[Vehicle].halfWidth();
    // The survey locations lie on the original OSM outline. Start the
    // approach at the actual front of the jamb or the side plinth.
    const double trim = Kind == nl::ImpactKind::Building ? (Sample == 2 ? 0.11 : 0.645) : 0.0;
    const auto origin = site.point + n * (width + trim) - direction * (distance - width + Lead);
    EnableFreedom();
    FreeWarp({origin, 0.055, angle}, Vehicle);
    if (Flight.flying || Sim->driving != Vehicle)
        return false;
    ViewYaw = angle;
    Weather = TargetWeather = 0.0;
    WeatherMode = 1;
    Sim->skytime = 955.0;
    constexpr double speed[] = {8.46, 22.2, 11.3, 15.3};
    if (Vehicle < 0)
        Sim->walking = direction * speed[0];
    else {
        auto& car = Sim->cars[Vehicle];
        car.speed = speed[Vehicle + 1];
        car.vel = direction * car.speed;
    }
    return true;
}

void ANingliuMode::ImpactShot(const FString& shot) {
    using K = nl::ImpactKind;
    const K kind = shot.Contains(TEXT("tree"))    ? K::Tree
                   : shot.Contains(TEXT("pole"))  ? K::Pole
                   : shot.Contains(TEXT("rail"))  ? K::Fence
                   : shot.Contains(TEXT("block")) ? K::Building
                                                  : K::Wall;
    const int vehicle = shot.Contains(TEXT("walk"))  ? -1
                        : shot.Contains(TEXT("car")) ? 0
                        : shot.Contains(TEXT("bus")) ? 2
                                                     : 1;
    const int sample = FCString::Atoi(*shot.Right(1));
    const bool scrape = shot.Contains(TEXT("slide"));
    if (!BeginImpact(vehicle, kind, sample, scrape ? 1.1 : 2.38, scrape ? 0.87 : 0.0)) {
        UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD unable to set up %s"), *shot);
        return;
    }
    if (shot.Contains(TEXT("rain"))) {
        Weather = TargetWeather = 0.946;
        WeatherMode = 3;
    }
    if (shot.Contains(TEXT("girl"))) {
        Person.Gender = 1;
        ApplyLook();
    }
    const double angle = ViewYaw;
    int tick = -1;
    for (int i = 0; i < 85; ++i) {
        nl::Commands keys;
        keys.view = angle;
        if (vehicle < 0 && tick < 0) {
            keys.throttle = 1.0;
            keys.sprint = true;
        }
        AdvanceGameplay(1.0 / 60.0, keys);
        if (Bump.active()) {
            if (tick < 0)
                tick = i;
            if (i >= tick + (shot.Contains(TEXT("late")) ? 48 : shot.Contains(TEXT("slow")) ? 16 : 5))
                break;
        }
    }
    if (tick < 0 || Bump.hit.kind != kind) {
        UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD impact %s expected %d actual %d"), *shot, int(kind),
               int(Bump.hit.kind));
        return;
    }
    bFirst = shot.Contains(TEXT("first"));
    ViewYaw = angle + (bFirst ? 0.0 : shot.Contains(TEXT("other")) ? 1.216 : vehicle < 0 ? 1.191 : -1.191);
    ViewPitch = vehicle < 0 ? -0.172 : vehicle == 1 ? -0.174 : -0.217;
    Zoom = vehicle < 0 ? 0.66 : vehicle == 1 ? 0.729 : 0.875;
    ViewIdle = 0.0;
    bViewSet = false;
    ToastTime = 0.0;
    UE_LOG(LogTemp, Display, TEXT("N219 IMPACT %s vehicle=%d material=%d time=%d speed=%.3f tangent=%.3f"),
           *shot, vehicle, int(kind), tick, Bump.hit.speed, Bump.hit.scrape);
}
