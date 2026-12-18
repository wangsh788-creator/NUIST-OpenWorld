#include "NingliuMode.h"
#include "VaultPose.h"
#include "LibraryPages.h"
#include "Components/SceneComponent.h"

FString ANingliuMode::SchoolName(int id) const {
    if (id < 0)
        id = School.site;
    if (id < 0 || id >= nl::planSites)
        return TEXT("教学楼");
    return FString(UTF8_TO_TCHAR(nl::teachingSite(id).name));
}

FString ANingliuMode::RoomLabel(int id, bool compact) const {
    if (School.social())
        return nl::commons::dorm(School.site)      ? TEXT("四人宿舍")
               : nl::commons::kitchen(School.site) ? TEXT("一层餐厅")
                                                   : TEXT("公共自习区");
    if (School.library())
        return id >= 0 && id < nl::library::Zones ? FString(UTF8_TO_TCHAR(nl::library::zones[id]))
                                                  : FString(TEXT("中央门厅"));
    if (School.mingde() && id < 0) {
        if (nl::mingde::inLink(School.pos))
            return TEXT("西连廊");
        return nl::mingde::inNorth(School.pos) ? TEXT("北楼门厅") : TEXT("南楼走廊");
    }
    if (School.changwang() && id < 0 && School.pos.z > 2.1)
        return School.level == 1 ? TEXT("二楼信息大厅") : TEXT("信息大厅");
    if (School.oufang() && id < 0 && School.pos.z > nl::oufang::join)
        return TEXT("二楼西门厅");
    if (!School.active() || id < 0 || id >= int(School.rooms.size()))
        return TEXT("公共走廊");
    const auto& r = School.rooms[id];
    if (School.elective()) {
        const char* name = School.changwang() ? nl::changwang::name(School.level, r.id, compact)
                                              : nl::oufang::name(School.level, r.id, compact);
        const FString title(UTF8_TO_TCHAR(name));
        return compact || r.kind == nl::RoomUse::Lounge
                   ? title
                   : FString::Printf(TEXT("%d%02d  ·  %s"), School.shownLevel(), r.id, *title);
    }
    const TCHAR* full[] = {TEXT("多媒体教室"), TEXT("计算机房"), TEXT("气象实验室"), TEXT("研讨教室"),
                           TEXT("自习阅览室"), TEXT("阶梯教室"), TEXT("休息区")};
    const TCHAR* brief[] = {TEXT("教室"), TEXT("机房"), TEXT("气象"), TEXT("研讨"),
                            TEXT("自习"), TEXT("阶梯"), TEXT("休息")};
    if (compact)
        return brief[int(r.kind)];
    if (r.kind == nl::RoomUse::Lounge)
        return TEXT("休息区");
    const auto prefix =
        School.mingde() ? (id < nl::mingde::southRooms ? TEXT("南楼  ") : TEXT("北楼  ")) : TEXT("");
    return FString::Printf(TEXT("%s%d%02d  ·  %s"), prefix, School.shownLevel(), r.id, full[int(r.kind)]);
}

int ANingliuMode::SchoolDoor() const {
    if (!Sim || bRide || Sim->driving >= 0 || Flight.flying || School.active() || Sim->inWater ||
        Sim->metro.inside())
        return -1;
    return nl::schoolEntrance(Sim->player);
}

void ANingliuMode::EnterSchool(int id) {
    if (!Sim || id < 0 || id >= nl::planSites || (!bSandbox && SchoolDoor() != id))
        return;
    const bool courtDoor =
        id == nl::mingde::index && SchoolDoor() == id && nl::mingde::entrance(Sim->player, 2.3);
    const bool north =
        id == nl::librarySite && SchoolDoor() == id && nl::teachingSite(id).local(Sim->player.p).z < 0.0;
    if (bSandbox) {
        CancelBus();
        Bump.reset();
        Gesture = {};
        Action.stop();
        Court.stop();
        bCourtTap = bCourtHeld = false;
        if (Track.active())
            Track.cancel();
        Sports.stop();
        SportKeys = {};
        ParkDriving();
        Flight.reset();
        ResetChallenge();
        bRide = false;
        Train->phase = nl::S8::Gone;
        Sim->metro.board(-1);
    }
    GuidedRoom = -1;
    bElevator = bTightCamera = false;
    RouteMode = TrackedBike = StationPath = -1;
    Route.clear();
    bAutoExit = false;
    ScanId = -1;
    ScanEnd = 0.0;
    AnnouncementTime = 0.0;
    bPausedStory = false;
    if (bSandbox || Pin.Label == SchoolName(id))
        ClearPin();
    Sim->posture.reset();
    School.enter(id);
    Tray = -1;
    if (north)
        nl::library::northLobby(School);
    if (courtDoor)
        nl::mingde::northLobby(School);
    if (School.library() && !Journal.entry(nl::Footprint::Library).unlocked())
        RecordVisit(nl::Footprint::Library);
    School.sync(*Sim);
    Lessons.Dirty = true;
    bFirst = false;
    Zoom = 1.0;
    ViewYaw = School.facing;
    ViewPitch = -0.107;
    ViewIdle = 0.0;
    bViewSet = false;
    Life->reset();
    Open(ENLPage::Play);
    Scene.Sound(TEXT("latch"), 0.242 * SoundVolume);
    if (School.social()) {
        if (nl::commons::kitchen(id) && StoryLive() && id == nl::commons::dining && Edition.meal >= 0 &&
            Edition.beat == nl::story::Beat::Table)
            Tray = Edition.meal;
        Note(SchoolName() + TEXT("   ·   ") + RoomLabel(0) + TEXT("     Y 室内导览    R 出楼"), 2.86);
    } else if (School.library())
        Note(TEXT("图书馆  ·  G 阅读    Y 楼层导览    V 视角    R 离馆"), 3.3);
    else if (School.changwang())
        Note(TEXT("长望楼   /   信息中心     穿过大厅，去 202 机房画一条气温曲线"), 4.1);
    else if (School.oufang())
        Note(TEXT("藕舫楼   /   二楼西门厅     往里走到教学区，按 Y 找 201 光学实验室"), 4.1);
    else if (School.mingde())
        Note(courtDoor ? TEXT("明德楼北楼  ·  从西连廊可到南楼，Y 查看导览")
                       : TEXT("明德楼南楼  ·  从西连廊可到北楼，Y 查看导览"),
             3.2);
    else
        Note(School.building().auditorium() ? TEXT("南阶教室  ·  走近空座按 F 坐下，按 G 打开投影")
                                            : SchoolName() + TEXT("  ·  Y 楼层导览    V 切换视角    R 出楼"),
             3.3);
    if (!bSandbox)
        Save(false);
}

void ANingliuMode::LeaveSchool(bool street) {
    if (!School.active())
        return;
    auto door =
        School.library() ? nl::library::outside(nl::library::usingNorth(School)) : School.building().outside();
    if (School.mingde() && nl::mingde::useNorth(School))
        door = nl::mingde::outside();
    const FString name = SchoolName();
    School.leave();
    Tray = -1;
    bElevator = bTightCamera = false;
    GuidedRoom = -1;
    bViewSet = false;
    Lessons.Dirty = true;
    Zoom = 1.0;
    if (!street)
        return;
    // The campus model has raised porches and stairs. Leave at the same
    // elevation and on the same side from which the door is reachable.
    door.ang = nl::turn(door.ang + nl::halfTurn);
    nl::Pose at = door;
    nl::FreeTravel::spot(*Sim, door, -1, at, 3.0);
    Sim->place(at.p, at.ang, at.h);
    ViewYaw = at.ang;
    ViewPitch = -0.143;
    ViewIdle = 0.0;
    Life->reset();
    Open(ENLPage::Play);
    Scene.Sound(TEXT("latch"), 0.236 * SoundVolume);
    Note(FString(TEXT("已走出")) + name, 1.7);
    if (!bSandbox)
        Save(false);
}

FString ANingliuMode::SchoolHint() const {
    if (!School.active())
        return {};
    if (School.social())
        return SocialHint();
    const int room = School.here();
    if (School.library()) {
        if (School.seat >= 0)
            return TEXT("F 起身     A / D 换座     G 阅读     L 台灯     V 视角");
        if (School.byDoor())
            return School.pos.z < 0.0 ? TEXT("F 走出北门     G 阅读     Y 楼层导览")
                                      : TEXT("F 走出南门     G 阅读     Y 楼层导览");
        if (School.byLift())
            return TEXT("F 呼叫电梯     Y 楼层导览     R 离馆");
        if (School.between >= 0)
            return TEXT("沿扶手走到平台，再折返另一侧     Y 导览");
        if (nl::library::atCounter(School.pos))
            return TEXT("F 查询馆藏     G 阅读     Y 楼层导览");
        if (School.closestSeat() >= 0)
            return TEXT("F 入座     G 阅读     L 台灯     Y 楼层导览");
        const int book = nl::library::shelf(School.pos, School.level);
        if (book >= 0)
            return FString::Printf(TEXT("F 翻阅《%s》     Y 楼层导览"),
                                   UTF8_TO_TCHAR(nl::library::catalogue[book].title));
        return TEXT("G 阅读     Y 楼层导览     V 视角     R 离馆");
    }
    if (School.mingde() && room < 0 && School.between < 0 && !School.byLift()) {
        if (School.byDoor())
            return nl::mingde::byNorth(School.pos) ? TEXT("F 走出北楼     Y 楼层导览     V 视角")
                                                   : TEXT("F 走出南楼     Y 楼层导览     V 视角");
        if (nl::mingde::inLink(School.pos))
            return TEXT("西连廊     北楼 08 – 11 室     南楼 01 – 07 室     Y 导览");
        return nl::mingde::inNorth(School.pos) ? TEXT("沿西连廊回南楼乘电梯     Y 导览     R 出楼")
                                               : TEXT("01 室西侧连廊通往北楼     Y 导览     R 出楼");
    }
    if (School.changwang()) {
        if (School.seat >= 0)
            return School.rooms[room].hasScreen() ? TEXT("O 数据绘图课    F 起身    G 投影    L 灯光    V 视角")
                                                  : TEXT("O 数据绘图课    F 起身    L 灯光    V 视角");
        if (School.byDoor())
            return TEXT("F 走向二楼平台     Y 楼层导览     V 视角");
        if (room < 0 && School.level == 1 && School.pos.z > 2.1)
            return TEXT("穿过大厅往左到 202 机房     Y 楼层导览     R 出楼");
    }
    if (School.oufang()) {
        if (School.seat >= 0)
            return School.rooms[room].hasScreen() ? TEXT("O 光学课    F 起身    G 投影    L 灯光    V 视角")
                                                  : TEXT("O 光学课     F 起身     L 灯光     V 视角");
        if (School.byDoor())
            return TEXT("F 走出西门     Y 楼层导览     V 视角");
        if (School.pos.z > nl::oufang::join)
            return TEXT("穿过展厅到教学区     Y 楼层导览     R 出楼");
    }
    if (School.seat >= 0)
        return School.rooms[room].hasScreen() ? TEXT("O 天气课    F 起身    G 投影    L 灯光    V 视角")
                                              : TEXT("O 天气课     F 起身     L 灯光     V 视角");
    if (School.byDoor())
        return TEXT("F   离开教学楼        Y   楼层导览        V   视角");
    if (School.byLift())
        return TEXT("F   呼叫电梯        Y   楼层导览        R   出楼");
    if (School.between >= 0)
        return TEXT("沿扶手走到平台，再折返另一侧        Y   导览");
    if (room >= 0) {
        const auto& r = School.rooms[room];
        const bool has = r.hasScreen();
        if (School.byDesk())
            return TEXT("F   操作讲台        G   切换课件        L   灯光");
        if (School.closestSeat() >= 0)
            return has ? TEXT("F   入座        G   投影        L   灯光        Y   导览")
                       : TEXT("F   入座        L   灯光        Y   导览");
        return has ? TEXT("G   切换投影        L   灯光        Y   楼层导览")
                   : TEXT("L   灯光        Y   楼层导览        R   出楼");
    }
    return TEXT("Y   楼层导览        V   视角        R   出楼");
}

void ANingliuMode::SchoolAction(int code) {
    if (code >= nl::ui::FirstBuilding && code < nl::ui::FirstBuilding + nl::directory::count) {
        EnterSchool(nl::directory::site(code - nl::ui::FirstBuilding));
        return;
    }
    if (code == nl::ui::Directory) {
        if (School.library())
            School.card.panel = nl::library::Panel::Plan;
        bElevator = false;
        Open(ENLPage::Directory);
        ToastTime = 0.0;
        return;
    }
    if (code >= nl::ui::FirstEntrance && code < nl::ui::FirstEntrance + nl::directory::count) {
        const int id = nl::directory::site(code - nl::ui::FirstEntrance);
        const auto at = nl::teachingSite(id).outside();
        if (TrackingRecovery() && CanPauseRecovery())
            TrackRecovery(false);
        ClearPin();
        Pin = {at.p, SchoolName(id), at.h, true};
        Open(ENLPage::Play);
        Note(Pin.Label + TEXT("  ·  已标记入口，步行到门前按 F"), 3.2);
        return;
    }
    if (!School.active())
        return;
    if (School.social()) {
        SocialAction(code);
        return;
    }
    int room = School.here();
    const auto& b = School.building();
#include "LibraryActions.inl"
    if (code == nl::ui::LeaveBuilding) {
        LeaveSchool();
        return;
    }
    if (code == nl::ui::InteractIndoors) {
        if (School.seat >= 0) {
            School.stand();
            School.sync(*Sim);
            bViewSet = false;
            Scene.Sound(TEXT("step_alt"), 0.117 * SoundVolume);
            return;
        }
        if (School.byDoor()) {
            LeaveSchool();
            return;
        }
        if (School.byLift()) {
            bElevator = true;
            Open(ENLPage::Directory);
            ToastTime = 0.0;
            return;
        }
        if (School.byDesk())
            code = nl::ui::RoomActivity;
        else if (School.sit(School.closestSeat())) {
            Journal.attend(School.site, CurrentTime(), JournalLive());
            School.sync(*Sim);
            SchoolSeatTime = Seconds;
            ViewYaw = School.facing;
            ViewPitch = School.library() ? -0.097 : School.rooms[room].laboratory() ? -0.243 : 0.017;
            bViewSet = false;
            ToastTime = 0.0;
            Scene.Sound(TEXT("step_alt"), 0.138 * SoundVolume);
            return;
        } else {
            Note(room >= 0 ? TEXT("走近空座或讲台。按 Y 查看本层布局。") : TEXT("按 Y 查看教室和电梯的位置。"),
                 2.3);
            return;
        }
    }
    if (code == nl::ui::SeatLeft || code == nl::ui::SeatRight) {
        if (School.changeSeat(code == nl::ui::SeatLeft ? -1 : 1)) {
            School.sync(*Sim);
            SchoolSeatTime = Seconds;
            ViewYaw = School.facing;
            ViewIdle = 0.0;
            bViewSet = false;
            ToastTime = 0.0;
            Scene.Sound(TEXT("step_alt"), 0.104 * SoundVolume);
        } else if (School.seat >= 0)
            Note(School.library() ? TEXT("本区暂时没有其他空座。") : TEXT("这间教室没有其他空座。"), 1.6);
        return;
    }
    if (code == nl::ui::RoomActivity || code == nl::ui::ToggleRoomLight) {
        if (room < 0 || School.between >= 0) {
            Note(TEXT("进入教室后可以使用。"), 1.65);
            return;
        }
        auto& s = School.state(room);
        if (code == nl::ui::RoomActivity) {
            if (!School.rooms[room].hasScreen()) {
                Note(TEXT("这里没有投影仪。"), 1.6);
                return;
            }
            const TCHAR* topics[] = {TEXT("气压场的判读"), TEXT("二叉树与查找"), TEXT("谐波与波形"),
                                     TEXT("雷达回波图")};
            const TCHAR* series[] = {TEXT("逐时气温曲线"), TEXT("逐小时温差"), TEXT("三点滑动平均"),
                                     TEXT("比较两条曲线")};
            const TCHAR* optics[] = {TEXT("光的反射"), TEXT("光的折射"), TEXT("临界角与全反射"),
                                     TEXT("用数据拟合折射率")};
            s.slide = s.slide >= 3 ? -1 : s.slide + 1;
            Note(s.slide < 0 ? TEXT("投影幕已收起")
                             : FString::Printf(TEXT("第 %d / 4 页    %s"), s.slide + 1,
                                               School.changwang() ? series[s.slide]
                                               : School.oufang()  ? optics[s.slide]
                                                                  : topics[s.slide]),
                 1.69);
        } else {
            s.dim = !s.dim;
            Note(s.dim ? TEXT("教室已关灯") : TEXT("教室已开灯"), 1.3);
        }
        Scene.Sound(TEXT("message"), 0.093 * SoundVolume);
        Lessons.Dirty = true;
        return;
    }
    if (code >= nl::ui::FirstFloor && code < 528) {
        const int floor = code - nl::ui::FirstFloor;
        if (floor >= b.levels || (!bSandbox && !School.byLift())) {
            Note(School.changwang() ? TEXT("请到走廊尽头的电梯前选层。")
                 : School.oufang()  ? TEXT("请到走廊北端的电梯前选层。")
                                    : TEXT("请到走廊西端的电梯前选层。"));
            return;
        }
        Sim->posture.reset();
        School.changeLevel(floor);
        School.sync(*Sim);
        GuidedRoom = -1;
        Lessons.Dirty = true;
        ViewYaw = School.facing;
        ViewPitch = -0.098;
        bViewSet = false;
        Open(ENLPage::Play);
        Scene.Sound(TEXT("message"), 0.327 * SoundVolume);
        Note(FString::Printf(TEXT("%s    %d 楼"), *SchoolName(), School.shownLevel()), 2.17);
        if (!bSandbox)
            Save(false);
        return;
    }
    if (code >= nl::ui::FirstRoom && code < nl::ui::FirstRoom + int(School.rooms.size())) {
        const int id = code - nl::ui::FirstRoom;
        const auto& r = School.rooms[id];
        if (!bSandbox) {
            GuidedRoom = id;
            Open(ENLPage::Play);
            Note(RoomLabel(id) + TEXT("  ·  已在楼层图中标出"), 2.0);
            return;
        }
        // Stand just inside the door with a view down the room. Prefer the
        // aisle at the rear if it is clear, so the board is in front of us.
        const double x = r.b - (r.kind == nl::RoomUse::Reading ? 0.956 : r.laboratory() ? 1.023 : 0.729);
        const double aisle =
            School.mingde() && id >= nl::mingde::southRooms ? r.gallery() : r.side() * School.hall;
        const nl::V choices[] = {{x, r.center() + r.side() * r.depth() * 0.357},
                                 {x, r.center()},
                                 {x, r.center() - r.side() * r.depth() * 0.34},
                                 {r.door, aisle + r.side() * 0.659},
                                 {(r.a + r.b) * 0.5, r.center()},
                                 {r.door, aisle - r.side() * School.hall}};
        School.stand();
        School.between = -1;
        GuidedRoom = -1;
        for (auto pt : choices)
            if (School.canStand(pt)) {
                School.pos = pt;
                break;
            }
        double goalY = r.center();
        if (r.kind == nl::RoomUse::Reading || r.kind == nl::RoomUse::Seminar)
            goalY -= r.side() * r.depth() * 0.124;
        School.facing = nl::turn(b.yaw + (nl::V{r.a + 0.410, goalY} - School.pos).yaw());
        Sim->posture.reset();
        School.smoothHeight = School.ground(School.pos);
        School.speed = 0.0;
        School.sync(*Sim);
        bFirst = true;
        ViewYaw = School.facing;
        ViewPitch = r.kind == nl::RoomUse::Forum ? -0.116 : -0.065;
        bViewSet = false;
        Open(ENLPage::Play);
        ToastTime = 0;
        Scene.Sound(TEXT("step_alt"), 0.133 * SoundVolume);
        return;
    }
}

void ANingliuMode::SchoolUpdate(double dt, nl::Commands cmd) {
    const int old = School.level;
    School.walk(*Sim, dt, cmd);
    if (old != School.level) {
        GuidedRoom = -1;
        Lessons.Dirty = true;
        Note(FString::Printf(TEXT("%s    %d 楼"), *SchoolName(), School.shownLevel()), 1.482);
    }
    if (GuidedRoom >= 0 && School.here() == GuidedRoom) {
        Note(FString(TEXT("已到达  ·  ")) + RoomLabel(GuidedRoom), 1.89);
        GuidedRoom = -1;
    }
}

void ANingliuMode::SchoolCamera(double dt) {
    const bool sitting = School.seat >= 0;
    const auto& b = School.building();
    const double a = ViewYaw - b.yaw;
    const auto front = nl::front(a), right = nl::right(a);
    const double h = School.smoothHeight;
    const auto* room = sitting ? &School.rooms[School.chairs[School.seat].room] : nullptr;
    const bool prone = Sim->posture.mode() == 2;
    const double lower = Sim->posture.mode() == 1 ? 0.334 : Sim->posture.mode() == 4 ? 0.224 : 0.0;
    const bool vaultCamera = Sim->traversal.visual() && !sitting && !Sim->posture.active() &&
                             !Action.posing() && Page != ENLPage::Photo;
    const auto vaultLens =
        vaultCamera ? nl::vaultpose::lens(Sim->traversal, Sim->player, Sim->cadence, Person.Gender == 1, 1.386)
                    : nl::vaultpose::Lens{};
    const double aimY = vaultCamera ? h + vaultLens.aim
                                    : h - lower * nl::ease(Sim->posture.alpha()) +
                                          (!sitting             ? Sim->posture.eye(1.386, Person.Gender == 1)
                                           : room->laboratory() ? 1.391
                                           : School.library()   ? 1.288
                                           : room->kind == nl::RoomUse::Seminar ? 1.238
                                                                                : 1.184);
    const double distance = nl::clamp(Zoom * (sitting                 ? 1.79
                                              : prone                 ? 3.22
                                              : Sim->posture.active() ? 2.87
                                                                      : 2.334),
                                      1.01, 3.78);
    const auto offset = right * (sitting ? 0.287 : 0.37) - front * (std::cos(ViewPitch) * distance);
    double endY = std::max(h + 0.256, aimY - std::sin(ViewPitch) * distance + (sitting ? 0.406 : 0.118));
    double available = School.sight(School.pos, School.pos + offset, aimY, endY);
    bool tight = available * distance < (bTightCamera ? 1.294 : 1.102);
    bool first = bFirst || Page == ENLPage::Photo || tight;
    bTightCamera = tight;
    const double lookPitch = vaultCamera ? std::max(-1.32, ViewPitch + vaultLens.pitch) : ViewPitch;
    const auto forward = FVector(std::cos(ViewYaw) * std::cos(lookPitch),
                                 std::sin(ViewYaw) * std::cos(lookPitch), std::sin(lookPitch));
    FVector eye, look;
    if (first) {
        const double bounce = 0.013 * std::sin(2.0 * Sim->cadence) * nl::clamp(School.speed / 3.0, 0.0, 1.0);
        double level = sitting ? (Person.Gender ? 1.212 : 1.276)
                               : Sim->posture.eye(Person.Gender ? 1.536 : 1.652, Person.Gender == 1);
        const auto lean = prone ? nl::front(School.facing - b.yaw) *
                                      ((Person.Gender ? 0.557 : 0.594) * nl::ease(Sim->posture.alpha()))
                                : front * (sitting ? 0.096 : 0.027);
        eye = FNLScene::World(b.world(School.pos + lean), h + level + bounce);
        if (vaultCamera)
            eye = FNLScene::World(vaultLens.p, vaultLens.h);
        look = eye + forward * 900.0;
        if ((vaultCamera && !People[Person.Gender].bArmsOnly) ||
            (!vaultCamera && !Action.posing() && !prone &&
             !(BagVisibleAllowed() && Bag.showing() && Bag.mode() == 1)) ||
            Page == ENLPage::Photo)
            People[Person.Gender].Show(false);
    } else {
        auto target = FNLScene::World(b.world(School.pos + offset * available), nl::mix(aimY, endY, available));
        eye = target;
        if (bViewSet && available > 0.995 && FVector::DistSquared(eye, SmoothEye) < 150.0 * 150.0)
            eye = FMath::Lerp(SmoothEye, eye, 1.0 - std::exp(-dt * 26.0));
        look = FNLScene::World(b.world(School.pos + right * (sitting ? 0.284 : 0.355)), aimY);
    }
    Scene.View(eye, look, Page == ENLPage::Photo ? PhotoFov : first ? (sitting ? 72.0 : 84.0) : 76.0);
    SmoothEye = eye;
    bViewSet = true;
}

void ANingliuMode::LessonAction(int Code) {
    if (Code == nl::ui::Lesson) {
        if (Page == ENLPage::Play && School.active() && !Record.pending() &&
            WeatherClass.open(WeatherLessons, nl::directory::course(School.site), School.seat >= 0,
                              !bSandbox)) {
            BeamAngle = nl::optics::initial(WeatherClass.index());
            ChartPoint = nl::chart::initial(WeatherClass.index());
            Open(ENLPage::Lesson);
            ToastTime = 0.0;
        }
        return;
    }
    if (Page != ENLPage::Lesson)
        return;
    if (Code == nl::ui::LeaveLesson || !WeatherClass.active() || School.seat < 0 ||
        WeatherClass.site() != nl::directory::course(School.site)) {
        Open(ENLPage::Play);
        KeyDelay = 0.106;
        return;
    }
    if (Code >= nl::ui::PreviousSample && Code <= nl::ui::ResetSample) {
        const auto page = WeatherClass.view();
        if (page != nl::LessonView::Feedback && page != nl::LessonView::Review)
            return;
        if (School.changwang()) {
            const int task = WeatherClass.index();
            ChartPoint = Code == nl::ui::ResetSample
                             ? nl::chart::initial(task)
                             : nl::chart::select(task, ChartPoint + (Code == nl::ui::PreviousSample ? -1 : 1));
        } else if (School.oufang()) {
            BeamAngle = Code == nl::ui::ResetSample
                            ? nl::optics::initial(WeatherClass.index())
                            : nl::optics::change(BeamAngle, Code == nl::ui::PreviousSample ? -1 : 1);
        }
        return;
    }
    bool change = false;
    if (Code >= nl::ui::FirstLessonAnswer && Code <= nl::ui::LastLessonAnswer) {
        change = WeatherClass.choose(WeatherLessons, Code - nl::ui::FirstLessonAnswer);
        if (change) {
            Scene.Sound(WeatherClass.correct() ? TEXT("stamp") : TEXT("step_alt"), 0.33 * SoundVolume);
            if (WeatherClass.index() == 2)
                Semester.studies.practice(WeatherClass.site(), AcademicTime(), WeatherClass.score());
            const auto event = !School.elective() && WeatherClass.index() == 2
                                   ? Contacts.study(WeatherClass.site(), ContactContext())
                                   : nl::ContactEvent::None;
            if (nl::CampusContacts::changed(event)) {
                ContactEventNotice(2, event);
                ContactSave();
            } else if (!bSandbox)
                Save(false);
        }
    } else if (Code == nl::ui::AdvanceLesson)
        change = WeatherClass.advance();
    else if (Code >= nl::ui::FirstReview && Code <= nl::ui::LastReview)
        change = WeatherClass.review(Code - nl::ui::FirstReview);
    else if (Code == nl::ui::RetryLesson)
        change = WeatherClass.retry();
    else if (Code == nl::ui::ReplayLesson)
        change = WeatherClass.review();
    if (change) {
        BeamAngle = nl::optics::initial(WeatherClass.index());
        ChartPoint = nl::chart::initial(WeatherClass.index());
        if (Code > nl::ui::LastLessonAnswer)
            Scene.Sound(TEXT("step_alt"), 0.21 * SoundVolume, 1.5);
        Hover = -1;
        Clicks.Reset();
        PhaseSeconds = 0.0;
    }
}
