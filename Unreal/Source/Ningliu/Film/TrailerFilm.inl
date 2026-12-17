// Promotional reel. Driven through the game world at 30 fps. The same
// recorded snapshot appears in the printed paper. Never touches Saved/Photos.
namespace nl::reel {
enum class Take {
    Dawn,
    Train,
    Glass,
    Fare,
    Name,
    Gate,
    Petals,
    Picture,
    Room,
    Meal,
    Night,
    School,
    Hall,
    Lesson,
    Library,
    Shelf,
    Survey,
    Letter,
    Sprint,
    Football,
    Hoops,
    Lean,
    Stairs,
    Driving,
    Climb,
    Tree,
    Window,
    Valley,
    Rain,
    Friends,
    Paper,
    Final
};

struct Cut {
    int end;
    Take action;
    const TCHAR* start;
};

constexpr Cut reel[] = {{120, Take::Dawn, TEXT("radarviewnear")},
                        {240, Take::Train, TEXT("s8")},
                        {300, Take::Glass, TEXT("cabin")},
                        {360, Take::Fare, TEXT("turnwide")},
                        {450, Take::Name, TEXT("metromark")},
                        {540, Take::Gate, TEXT("gate")},
                        {600, Take::Petals, TEXT("bloom")},
                        {720, Take::Picture, TEXT("photo")},
                        {810, Take::Room, TEXT("room219first")},
                        {900, Take::Meal, TEXT("noodlemealsidefirst")},
                        {960, Take::Night, TEXT("gymnight")},
                        {1020, Take::School, TEXT("shangwide")},
                        {1080, Take::Hall, TEXT("md05linkfp")},
                        {1140, Take::Lesson, TEXT("study3roomslide")},
                        {1230, Take::Library, TEXT("librarywide")},
                        {1290, Take::Shelf, TEXT("lib05shelffp")},
                        {1350, Take::Letter, TEXT("issuereport")},
                        {1440, Take::Survey, TEXT("issuesurvey")},
                        {1500, Take::Sprint, TEXT("trackdusk")},
                        {1590, Take::Football, TEXT("trackdusk")},
                        {1710, Take::Hoops, TEXT("gym")},
                        {1800, Take::Lean, TEXT("leanstraight")},
                        {1860, Take::Stairs, TEXT("wcstep")},
                        {1950, Take::Driving, TEXT("wcdrivechase")},
                        {2010, Take::Climb, TEXT("vaultclimbgirlstart")},
                        {2085, Take::Tree, TEXT("breaktree3")},
                        {2160, Take::Window, TEXT("breakthin")},
                        {2250, Take::Valley, TEXT("valleyroof")},
                        {2310, Take::Rain, TEXT("qixwide")},
                        {2460, Take::Friends, TEXT("issuefinalnear")},
                        {2580, Take::Paper, TEXT("issuecover")},
                        {2700, Take::Final, TEXT("radarview")}};
static_assert(reel[UE_ARRAY_COUNT(reel) - 1].end == 90 * 30);
}

void ANingliuMode::TrailerFilm() {
    using Take = nl::reel::Take;
    constexpr int warm = 48;
    constexpr int total = 90 * FilmRate;
    constexpr double dt = 1.0 / FilmRate;
    ++TestFrame;
    if (FilmFrame >= total) {
        if (TestFrame == warm + total + 1) {
            UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this, EAudioRecordingExportType::WavFile,
                                                                      TEXT("mix"), TestDir);
            UE_LOG(LogTemp, Display, TEXT("N219 TRAILER COMPLETE %d frames %d shots"), FilmFrame,
                   int(UE_ARRAY_COUNT(nl::reel::reel)));
        }
        if (TestFrame == warm + total + 31)
            FPlatformMisc::RequestExit(false);
        return;
    }
    const auto& cut = nl::reel::reel[TestIndex];
    const Take take = cut.action;
    const int first = TestIndex == 0 ? 0 : nl::reel::reel[TestIndex - 1].end;
    const int local = FilmFrame - first;
    const double t = local * dt;
    const double u = double(local) / (cut.end - first - 1);
    const double ease = 0.58 * nl::ease(u) + 0.42 * u;
    const auto is = [&](Take id) {
        return take == id;
    };
    // In live play the old sky dissolves into the next. A hard cut or a
    // time-lapse needs the sky of the exact exposure without adding game ticks.
    Scene.Climate.SnapNext =
        TestFrame == 1 || (TestFrame > warm && (!local || is(Take::Dawn) || is(Take::Final)));
    const bool crash = is(Take::Window) || is(Take::Tree);
    const int sportTake = is(Take::Football) ? 1 : is(Take::Hoops) ? 2 : is(Take::Sprint) ? 3 : 0;
    const auto slate = TestDir / TEXT("frame_00713.png");
    const auto dolly = [&](FVector a, FVector b, FVector c, FVector d, double angle) {
        bBreakFraming = true;
        BreakEye = FMath::Lerp(a, b, ease);
        BreakAim = FMath::Lerp(c, d, ease);
        CaptureFov = angle;
    };
    const auto world = [](double x, double z, double h) {
        return FNLScene::World(nl::V{x, z}, h);
    };
    if (TestFrame == 1 || (!local && FilmFrame > 0)) {
        Scene.bSilent = true;
        if (crash) {
            using K = nl::ImpactKind;
            Start(false);
            bool ok = DriveImpact(cut.start);
            if (ok) {
                FilmSurface = Damage.sites.front().point;
                FilmNormal = Damage.sites.front().normal;
            }
            Start(false);
            if (is(Take::Window)) {
                EnableFreedom();
                nl::Pose pose{{-1321.846301, -75.553028}, 0.055, 2.992582};
                pose.p = pose.p - nl::front(pose.ang) * 4.52;
                FreeWarp(pose, 0);
                ViewYaw = pose.ang;
                auto& car = Sim->cars[0];
                car.pose = pose;
                car.speed = 22.2;
                car.vel = nl::front(pose.ang) * car.speed;
            } else
                ok = ok && BeginImpact(0, K::Tree, 3, 14.35);
            Weather = TargetWeather = 0.0;
            WeatherMode = 1;
            Sim->skytime = 917.0;
            if (!ok) {
                UE_LOG(LogTemp, Error, TEXT("N219 TRAILER impact setup failed %d"), FilmFrame);
            }
        } else if (sportTake)
            Start(false);
        else
            SetTestShot(FString(cut.start));
        Scene.bSilent = false;
        bFilmHide = !(is(Take::Paper) || is(Take::Letter) || is(Take::Survey));
        bMusic = false;
        SoundVolume = 0.82;
        ToastTime = 0.0;
        bViewSet = false;
        if (is(Take::Dawn) || is(Take::Final)) {
            WeatherMode = 1;
            Weather = TargetWeather = is(Take::Dawn) ? 0.105 : 0.29;
        }
        if (is(Take::Fare)) {
            const auto& g = City.gates[0];
            Sim->place(g.at(0.0, -1.39), g.out.yaw(), g.level);
            ViewYaw = g.out.yaw();
            ViewPitch = -0.26;
            bFirst = true;
        }
        if (is(Take::Picture))
            Sim->skytime = 1014.0;
        if (is(Take::Room))
            Sim->skytime = 1064.0;
        if (is(Take::Meal)) {
            Sim->skytime = 1067.0;
            Tray = 2;
        }
        if (is(Take::Letter))
            Sim->skytime = 576.0;
        if (is(Take::Survey) &&
            (bSandbox || FieldUI.id() != 5 || FieldUI.answer() < 0 || Page != ENLPage::Observation)) {
            UE_LOG(LogTemp, Error, TEXT("N219 TRAILER missing stadium survey"));
        }
        if ((is(Take::Climb) || is(Take::Stairs) || is(Take::Driving) || is(Take::Lean)) && !bSandbox)
            EnableFreedom();
        if (is(Take::Climb)) {
            FilmSurface = Sim->player.p;
            FilmNormal = nl::front(Sim->player.ang);
        }
        if (is(Take::School) || is(Take::Hall) || is(Take::Lesson))
            Sim->skytime = 505.0;
        if (is(Take::Shelf) || is(Take::Library))
            Sim->skytime = 567.0;
        if (is(Take::Lean)) {
            FreeWarp({nl::hall::world(-5.0, -128.0), 0.055, -nl::hall::angle}, 1, false);
            auto& bike = Sim->cars[1];
            bike.speed = 7.5;
            bike.vel = nl::front(bike.pose.ang) * 7.5;
            ViewYaw = bike.pose.ang - 0.7;
            Person.Gender = 1;
            ApplyLook();
        }
        if (is(Take::Driving)) {
            auto& car = Sim->cars[0];
            const auto& drive = City.cuts[3];
            const double along = drive.end() - 19.8;
            car.pose = {drive.at(along, -1.83), drive.level(along), (drive.tangent(along) * -1.0).yaw()};
            car.speed = 10.8;
            car.vel = nl::front(car.pose.ang) * car.speed;
            ViewYaw = car.pose.ang;
            ViewIdle = 3.0;
            Zoom = 0.86;
            bViewSet = false;
        }
        if (is(Take::Friends)) {
            PhaseSeconds = 2.15;
            Sim->skytime = 995.0;
        }
        if (is(Take::Valley)) {
            Sim->skytime = 1054.0;
            WeatherMode = 1;
            Weather = TargetWeather = 0.09;
        }
        if (is(Take::Rain)) {
            Sim->skytime = 1037.0;
            WeatherMode = 3;
            Weather = TargetWeather = 0.82;
        }
        if (is(Take::Paper)) {
            if (!FilmReading.valid() || !(Edition.field == FilmReading)) {
                UE_LOG(LogTemp, Error, TEXT("N219 TRAILER newspaper reading mismatch"));
            } else
                UE_LOG(LogTemp, Display,
                       TEXT("N219 TRAILER newspaper wind station=5 minute=%d dir=%d speed10=%d"),
                       FilmReading.minute, FilmReading.direction, FilmReading.speed10);
            IssuePhoto = TEXT("NUIST-Reel.png");
            IFileManager::Get().MakeDirectory(*PhotoDirectory(), true);
            const auto path = PhotoDirectory() / IssuePhoto;
            const auto result = IFileManager::Get().Copy(*path, *slate, true, true);
            PrintPhoto = nullptr;
            PrepareIssuePhoto();
            if (result != COPY_OK || !PrintPhoto) {
                UE_LOG(LogTemp, Error, TEXT("N219 TRAILER missing group photo"));
            }
        }
        UE_LOG(LogTemp, Display, TEXT("N219 TRAILER cut %d %s frames %d-%d"), TestIndex, cut.start, first,
               cut.end - 1);
    }
    if (is(Take::Dawn) || is(Take::Final)) {
        const bool sun = is(Take::Dawn);
        const double a = sun ? ease : 0.94 - 0.24 * ease;
        Sim->skytime = sun ? 355.0 + 91.0 * ease : 1131.0 + 67.0 * ease;
        bBreakFraming = true;
        BreakEye = world(-1597.0 - 37.0 * a, 94.0 - 14.0 * a, 47.0 - 26.0 * a);
        BreakAim = sun ? world(-1537.0 - 2.0 * a, 208.0 + 1.5 * a, 72.0 - 16.0 * a)
                       : world(-1516.0 + 3.0 * ease, 191.0 - 2.0 * ease, 55.0 + 4.0 * ease);
        CaptureFov = 20.0 + 14.0 * a;
    }
    if (TestFrame <= warm)
        return;
    if (!FilmFrame)
        UAudioMixerBlueprintLibrary::StartRecordingOutput(this, 91.0f);
    nl::Commands cmd;
    cmd.view = ViewYaw;
    Gesture = {};
    bCourtHeld = bCourtTap = false;
    if (sportTake) {
#include "TrailerSports.inl"
    } else {
        if (is(Take::Glass)) {
            bRailManual = true;
            RailPan = -0.73 + 0.82 * ease;
            RailPitch = 0.04 - 0.11 * ease;
        }
        if (is(Take::Fare)) {
            if (local == 5)
                Interact();
            cmd.throttle = local > 18 ? 1.0 : 0.0;
            ViewPitch = -0.247 + 0.206 * ease;
        }
        if (is(Take::Name)) {
            dolly(world(-1144.626, 415.322, 4.85), world(-1141.115, 410.845, 5.96),
                  world(-1122.993, 405.070, 11.50), world(-1122.895, 404.682, 11.73), 46.0);
        }
        if (is(Take::Gate)) {
            cmd.throttle = 0.84;
            cmd.view = -1.331;
            ViewYaw = -1.31 - 0.12 * ease;
            ViewPitch = -0.095 + 0.12 * ease;
        }
        if (is(Take::Petals)) {
            bBreakFraming = true;
            CaptureFov = 67.0;
            Sim->skytime = 982.0;
            BreakEye = FMath::Lerp(world(-2329.683, 469.419, 1.510), world(-2317.749, 466.441, 1.750), u);
            BreakAim = FMath::Lerp(world(-2299.868, 465.081, 4.380), world(-2287.795, 462.677, 5.100), u);
        }
        if (is(Take::Picture)) {
            PhotoFov = 61.0 - 22.0 * nl::ease(u * 1.1);
            if (local == 112)
                Scene.Sound(TEXT("shutter"), 0.4);
        }
        if (is(Take::Room) || is(Take::Meal) || is(Take::Lesson) || is(Take::Shelf) || is(Take::Night)) {
            ViewYaw = nl::turn(ViewYaw + dt * (is(Take::Room)    ? 0.125
                                               : is(Take::Meal)  ? -0.098
                                               : is(Take::Shelf) ? 0.126
                                               : is(Take::Night) ? 0.106
                                                                 : -0.098));
            ViewPitch += dt * (is(Take::Shelf) ? -0.047 : 0.023);
        }
        if (is(Take::School)) {
            dolly(world(-1890.835, 285.574, 1.76), world(-1897.755, 283.783, 1.95),
                  world(-1903.698, 269.288, 5.78), world(-1903.717, 269.291, 6.3), 56.0);
        }
        if (is(Take::Hall)) {
            cmd.throttle = 0.93;
            cmd.view = School.facing;
            ViewPitch = -0.072 + 0.046 * ease;
            ViewYaw = nl::turn(cmd.view + 0.066 * ease);
        }
        if (is(Take::Library)) {
            dolly(world(-2358.293, 419.1, 1.8), world(-2364.592, 412.06, 2.91),
                  world(-2384.221, 403.101, 17.53), world(-2384.449, 403.128, 18.26), 50.0);
        }
        if (is(Take::Survey) && local == 58 && FieldUI.answer() >= 0) {
            Act(nl::ui::FirstDirection + FieldUI.answer());
            Act(nl::ui::SubmitReading);
            FilmReading = FieldBook.entry(5).latest;
            if (!FilmReading.valid() || !(FilmReading == FieldUI.reading())) {
                UE_LOG(LogTemp, Error, TEXT("N219 TRAILER failed to record wind"));
            } else
                UE_LOG(LogTemp, Display,
                       TEXT("N219 TRAILER recorded wind station=5 minute=%d dir=%d speed10=%d"),
                       FilmReading.minute, FilmReading.direction, FilmReading.speed10);
        }
        if (is(Take::Lean)) {
            const auto& bike = Sim->cars[1];
            cmd.throttle = 0.24;
            cmd.steer = 0.47 * nl::ease((t - 0.17) / 0.31) * nl::ease((1.95 - t) / 0.82);
            ViewIdle = 0;
            ViewYaw = nl::turn(bike.pose.ang - 0.70 + 0.80 * u);
            ViewPitch = -0.142;
            Zoom = 0.79;
        }
        if (is(Take::Stairs)) {
            cmd.view = City.cuts[2].tangent(0.0).yaw();
            cmd.throttle = 1.0;
            cmd.sprint = true;
            ViewYaw = cmd.view + 0.025 * std::sin(t * 1.41);
            ViewPitch = -0.275 + 0.245 * ease;
        }
        if (is(Take::Driving)) {
            const auto& car = Sim->cars[0];
            const auto& drive = City.cuts[3];
            const auto ahead = drive.at(drive.local(car.pose.p).x - 7.1, -1.83) - car.pose.p;
            const double angle =
                std::atan2(2.0 * car.axle() * ahead.dot(nl::right(car.pose.ang)), std::max(0.1, ahead.size2()));
            cmd.steer = nl::clamp(angle * (1.0 + std::abs(car.speed) * 0.058) / 0.624, -1.0, 1.0);
            cmd.speedLimit = 11.8;
            cmd.throttle = car.speed < 11.15 ? 1.0 : 0.19;
            ViewIdle = 0.0;
            ViewYaw = nl::turn(car.pose.ang + 0.37 * nl::turn(ahead.yaw() - car.pose.ang));
            ViewPitch = -0.148;
        }
        if (is(Take::Climb)) {
            cmd.view = Sim->player.ang;
            cmd.jump = local == 4;
            cmd.jumpHeld = local >= 4;
            cmd.allowTraversal = true;
            cmd.throttle = local >= 4 && local <= 49 ? 1.0 : 0.0;
            ViewYaw = nl::turn(cmd.view + 1.39 - 0.77 * ease);
            ViewPitch = -0.178;
            Zoom = 0.895;
            if (local == 17 && !Sim->traversal.active()) {
                UE_LOG(LogTemp, Error, TEXT("N219 TRAILER climb did not start"));
            }
        }
        if (is(Take::Valley)) {
            cmd.throttle = 0.61;
            cmd.steer = -0.38;
            Flight.ascend = 0.156;
            ViewYaw = nl::turn(ViewYaw + dt * 0.063);
            ViewPitch = -0.419 - 0.105 * ease;
        }
        if (is(Take::Rain)) {
            ViewYaw = -0.214 + 0.1 * ease;
            ViewPitch = 0.19 + 0.21 * ease;
        }
        AdvanceGameplay(dt, cmd);
        if (is(Take::Climb)) {
            const double arc = std::sin(nl::halfTurn * u);
            const auto eye =
                FilmSurface - FilmNormal.cw() * (4.36 + 0.74 * arc) + FilmNormal * (-1.75 + 6.33 * ease);
            const auto look = FilmSurface + FilmNormal * (2.39 * ease);
            bBreakFraming = true;
            CaptureFov = 59.0;
            BreakEye = FNLScene::World(eye, 2.86 + 1.13 * arc);
            BreakAim = FNLScene::World(look, 1.04 + 1.21 * arc);
        }
        if (is(Take::Lean) && Sim->impact > 0.5) {
            UE_LOG(LogTemp, Error, TEXT("N219 TRAILER unexpected scooter impact %d"), FilmFrame);
        }
        if (is(Take::Fare) && local == 59 && Sim->metro.inside()) {
            UE_LOG(LogTemp, Error, TEXT("N219 TRAILER gate did not open"));
        }
        if (crash) {
            const bool tree = is(Take::Tree);
            const double lead =
                tree ? 1.0 - nl::ease((local + 3.0) / 23.0) : 0.5 * (1.0 - nl::ease(local / 13.0));
            const double drop = nl::ease((local - 23.0) / 21.0);
            const auto eye = FilmSurface + FilmNormal.cw() * (tree ? 10.64 - ease * 1.47 : 6.36 - ease * 1.72) +
                             FilmNormal * (tree ? 4.54 - ease * 1.48 : 7.82 - ease * 1.56);
            const auto aim = FilmSurface +
                             FilmNormal * (tree ? 5.36 * lead - 2.66 * drop : 5.85 * lead + 0.81 - 0.49 * drop);
            bBreakFraming = true;
            BreakEye = FNLScene::World(eye, tree ? 4.42 - 0.87 * ease : 2.17 + 0.74 * ease);
            BreakAim = FNLScene::World(aim, tree ? 2.08 - 0.98 * drop : 1.37);
            if (!tree) {
                const double close = nl::ease((local - 12.0) / 63.0);
                BreakEye = FMath::Lerp(BreakEye, FNLScene::World(FilmSurface + FilmNormal * 2.44, 1.79), close);
                BreakAim = FMath::Lerp(BreakAim, FNLScene::World(FilmSurface - FilmNormal * 1.48, 1.23), close);
            }
            if (local == 44 && (Damage.sites.empty() || (!tree && !BreakView.Glass(0)))) {
                UE_LOG(LogTemp, Error, TEXT("N219 TRAILER did not hit object %d"), FilmFrame);
            }
        }
    }
    ToastTime = 0.0;
    DeltaFrame = dt;
    // Test the entire pan and the landing. Both can change for less than
    // half a second, which a sparse contact sheet cannot detect.
    if (!bFilmProof || local % 15 == 0 || FilmFrame == 713 || FilmFrame == cut.end - 1 || is(Take::Glass) ||
        is(Take::Climb)) {
        const auto dest = TestDir / FString::Printf(TEXT("frame_%05d.png"), FilmFrame);
        FScreenshotRequest::RequestScreenshot(dest, false, false);
    }
    if (++FilmFrame >= cut.end)
        ++TestIndex;
}
