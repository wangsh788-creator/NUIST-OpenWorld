#include "NingliuMode.h"
#include "CampusReadings.h"

void ANingliuMode::GuideTo(nl::V pos, const TCHAR* Title, double h) {
    Goal = {pos, FString(Title), h, true};
}

void ANingliuMode::RefreshTrackedBike() {
    if (!Bikes.onQuest() || Sim->driving == nl::BikeFleet::own)
        bReturnLater = false;
    if (Pin.IsSet && Pin.ParkingPost >= 0 && (!Bikes.valid(Sim->driving) || TrackingRecovery()))
        ResumeWalk();
    if (TrackedBike >= 0 && Pin.IsSet) {
        if (!Bikes.selectable(*Sim, TrackedBike)) {
            const bool flat = Bikes.knownEmpty(TrackedBike);
            ClearPin();
            if (Page != ENLPage::Scan)
                Note(flat ? TEXT("这辆车没电了，按 K 换一辆。") : TEXT("标记的车暂时不可用，按 K 换一辆。"),
                     3.5);
        } else {
            const auto& bike = Sim->cars[TrackedBike].pose;
            Pin.Location = bike.p;
            Pin.Height = bike.h;
            const bool found = Sim->driving < 0 && Bikes.canInteract(*Sim, TrackedBike);
            if (found && !bFoundBike && Page == ENLPage::Play && !CanMeetFriends())
                Note(TEXT("已找到标记的电动车，按 F 使用。"));
            bFoundBike = found;
        }
    }
}

void ANingliuMode::GuideRecovery(nl::V p) {
    const bool beside = Sim->driving == nl::BikeFleet::own;
    const auto target = Bikes.goal(*Sim);
    if (!beside) {
        GuideTo(target, Bikes.stage == 1 ? TEXT("校外取车点") : TEXT("自有电动车"),
                Sim->cars[nl::BikeFleet::own].pose.h);
        QuestLine = Bikes.stage == 1 ? TEXT("去校外取回被拖走的电动车")
                    : Bikes.stage == 3 && !City.inCampusAt(p, Sim->focus().h)
                        ? TEXT("绕到校门步行进校，再去取车")
                        : TEXT("回到橙色电动车旁按 F");
    } else if (Bikes.stage == 2) {
        if (Sim->escort >= 0) {
            const auto& g = City.guards[Sim->escort];
            GuideTo(g.center - g.out * 2.4, TEXT("门岗内侧"));
            QuestLine = Sim->slipping  ? TEXT("正在进校，推过门岗")
                        : Sim->forcing ? TEXT("强行进校  ·  通过当前门岗")
                                       : TEXT("已登记，推过当前门岗");
        } else {
            const int post = Bikes.timingPost(*Sim);
            if (Bikes.wallRoute) {
                GuideTo(target, TEXT("围墙外侧"), Bikes.wallGoal.h);
                QuestLine = TEXT("推到围墙边，按住 G 蓄力");
            } else if (post >= 0) {
                const auto& g = City.guards[post];
                GuideTo(g.center - g.out * 1.55, TEXT("门岗内侧"));
                QuestLine = TEXT("观察保安，等他转身");
            } else {
                GuideTo(target, TEXT("东苑南门"));
                QuestLine = TEXT("推到门岗等时机，或按 J 找围墙");
            }
        }
    } else {
        GuideTo(target, TEXT("指定停车位"));
        QuestLine =
            (target - p).len() <= 5.0 ? TEXT("到车位了，停稳后按 F 下车") : TEXT("骑到指定停车位，停好后按 F");
    }
}

void ANingliuMode::GuideStationExit(const nl::Pose& f) {
    const auto p = f.p;
    const auto& pass = Sim->metro;
    auto& Path = City.paths[StationPath];
    if (OnRoute == 0)
        OnRoute = 1;
    if (!bAutoExit && f.h < 0.8 && (p - Path.back().p).len() < 4.8)
        StationPath = -1;
    else {
        for (int j = OnRoute; j < (int)Path.size(); j++) {
            if ((p - Path[j].p).len() < (bAutoExit ? 0.55 : 1.47) && std::abs(f.h - Path[j].h) < 1.28)
                OnRoute = j + 1;
        }
        if (OnRoute >= (int)Path.size() || ((p - Path[0].p).len() > 103 && f.h < 0.8))
            StationPath = -1;
        else {
            const auto& q = Path[OnRoute];
            if (bSandbox) {
                QuestLine =
                    bAutoExit ? TEXT("自动出站  ·  全线免票") : TEXT("J 自动出站  ·  Z 起飞  ·  Q 漫游面板");
                GuideTo(q.p, StationPath < 2 ? TEXT("2 号口") : TEXT("卸甲甸站出口"), q.h);
            } else if (pass.inside() && OnRoute >= 8) {
                const auto& g = City.gates[StationPath / 2 * 2];
                QuestLine = pass.live() ? TEXT("指示灯转绿后通过闸机") : TEXT("走到闸机前，按 F 刷码出站");
                GuideTo(g.at(0.0, -1.2), TEXT("出站闸机"), g.level);
                return;
            } else if (StationPath >= 2) {
                QuestLine =
                    pass.inside() ? TEXT("坐过站了  ·  按 R 可换到返程站台") : TEXT("已验票，沿通道下楼到街面");
                GuideTo(q.p, TEXT("卸甲甸站出口"), q.h);
            } else {
                QuestLine = f.h > 8.0 ? TEXT("沿站台指示前往站厅") : TEXT("从 2 号口出站，前往东苑");
                GuideTo(q.p, OnRoute < 6 ? TEXT("站厅") : TEXT("2 号口"), q.h);
            }
        }
    }
}

void ANingliuMode::GuideArrival(const nl::Pose& f) {
    const auto p = f.p;
    const bool east = p.x > -1790 && p.z > -140 && p.z < 439 && City.inCampusAt(p, f.h);
    const bool northRoute = p.x > -1240 && p.z < 312;
    if (!PassedGate && east) {
        PassedGate = northRoute ? 2 : 1;
        if (bTest)
            UE_LOG(LogTemp, Display, TEXT("N219 VERIFY crossed=%d x=%.2f z=%.2f"), PassedGate, p.x, p.z);
        if (QuestStep < 3) {
            QuestStep = 2;
            Note(TEXT("室友群  ·  我们在气象楼南边广场，抬头就能看到雷达球。"), 5.0);
            Scene.Sound(TEXT("message"), SoundVolume * 0.42);
        }
    }
    if (QuestStep >= 3) {
        QuestLine = StoryTask();
        Goal = StoryGoal();
    } else if ((p - City.stations[1].p).len() < 340) {
        QuestLine = TEXT("回到卸甲甸站，换乘反向列车");
        GuideTo(City.paths[3].back().p, TEXT("卸甲甸站"));
    } else if (!PassedGate && !east && p.x > -1450) {
        if (northRoute || (p.x > -1170 && p.z < 401)) {
            QuestLine = TEXT("沿六合大道北行，从九柱校门进校");
            if (p.z > 186)
                GuideTo({-1083.2, 165.8}, TEXT("东苑大门"));
            else
                GuideTo({-1126.62, 138.98}, TEXT("九柱校门"));
        } else {
            QuestLine = TEXT("沿龙山北路向西，进入东苑南门");
            if (p.x > -1303)
                GuideTo({-1344.17, 453.2}, TEXT("龙山北路"));
            else
                GuideTo({-1351.76, 402.05}, TEXT("东苑南门"));
        }
    } else {
        QuestLine = LateForPhoto() ? TEXT("室友还在气象楼南广场等你") : TEXT("17:30 前到气象楼南广场合影");
        if (p.x < -1753 && p.x > -2250 && p.z > 330 && p.z < 560 && City.cuts.size() >= 4 &&
            City.cuts[2].stairs()) {
            const auto& c = City.cuts[Sim->driving >= 0 ? 3 : 2];
            GuideTo(c.at(c.end() + 0.83), c.stairs() ? TEXT("经文畅楼梯往东苑") : TEXT("沿文畅隧道往东苑"));
        } else if (p.x < -1780 && p.z < 620 && p.z > -75)
            GuideTo({-1796.78, 208.8}, TEXT("文达地下通道"), -4.4);
        else if (p.x > -1454 && p.z < 214)
            GuideTo({-1462.6, 163.8}, TEXT("沿主路过桥"));
        else if (p.x > -1440 && p.z > 270)
            GuideTo({-1514.58, 396.58}, TEXT("转向气象楼"));
        else if (p.z > 312 && p.x > -1610)
            GuideTo({-1529.78, 315.46}, TEXT("气象楼环岛"));
        else
            GuideTo({-1527.34, 253.46}, TEXT("室友合影"));
        if (NearStory()) {
            QuestStep = 2;
            QuestLine = Sim->driving >= 0 ? TEXT("室友到了，先停车下车") : TEXT("室友都到了，按 F 合影");
        }
    }
}

void ANingliuMode::UpdateMission() {
    if (!Sim)
        return;
    Goal = {};
    if (School.active()) {
        QuestLine = RoomLabel(School.here());
        return;
    }
    if (bRide) {
        QuestLine = RouteHint();
        return;
    }
    if (Line.state.aboard) {
        const int stop = Line.state.requested ? Line.state.exitStop : Line.nextStop();
        QuestLine = FString(Line.state.requested ? TEXT("预约下车  ·  ") : TEXT("下一站  ·  ")) +
                    UTF8_TO_TCHAR(Line.stops[stop].name);
        return;
    }
    auto f = Sim->focus();
    auto p = f.p;
    RefreshTrackedBike();
    const auto& pass = Sim->metro;
    if (bSandbox && (Flight.flying || (StationPath < 0 && Sim->returnBike < 0 && !Bikes.onQuest()))) {
        QuestLine = Pin.IsSet                   ? Pin.Label
                    : Flight.flying             ? TEXT("自由飞行  ·  Q 漫游面板")
                    : Sim->forcing              ? TEXT("正在冲过门岗")
                    : GuardHere() >= 0          ? TEXT("双向通行  ·  可自愿查验")
                    : City.gateAt(f, 4.75) >= 0 ? TEXT("闸机自动开放  ·  全线免票")
                                                : TEXT("Q 漫游面板  ·  Z 自由飞行");
        Goal = Pin;
        return;
    }
    if (!pass.inside() && StationPath < 0 && Sim->driving < 0 && City.gateAt(f, 4.75) >= 0) {
        QuestLine = pass.crossed ? TEXT("行程已结束，沿通道前往出口") : TEXT("乘坐 S8 请在闸机前刷码进站");
        return;
    }
    if (pass.inside() && StationPath < 0 && pass.site >= 0 && pass.site < 2) {
        const auto& platform = City.paths[pass.site ? 3 : 0];
        QuestLine = IsAtStation() ? TEXT("按 F 上车，按 R 切换站台")
                    : pass.site   ? TEXT("前往信息工程大学方向站台")
                                  : TEXT("前往卸甲甸方向站台");
        const auto& q = platform[f.h < 7.6 ? 6 : 0];
        GuideTo(q.p, pass.site ? TEXT("信息工程大学方向") : TEXT("卸甲甸方向"), q.h);
        return;
    }
    if (Sim->returnBike >= 0 && Sim->returnPost >= 0) {
        const auto& g = City.guards[Sim->returnPost];
        const auto& bike = Sim->cars[Sim->returnBike];
        const double lane = g.across(bike.home.p);
        GuideTo(g.center + g.out.cw() * lane - g.out * 2.75, TEXT("校门内侧"));
        QuestLine = Sim->forcing       ? TEXT("强行进校  ·  通过当前门岗")
                    : Sim->escort >= 0 ? TEXT("已查验  ·  沿通道推行入校")
                                       : TEXT("校门挑战  ·  可直接骑入或按 X 冲刺");
        return;
    }
    if (Bikes.toss.active()) {
        QuestLine = Bikes.toss.released ? TEXT("车过墙，人走门") : TEXT("松开 G 把车抛过围墙");
        return;
    }
    if (TrackingRecovery() && StationPath < 0) {
        GuideRecovery(p);
        return;
    }
    if (bSandbox && StationPath < 0) {
        QuestLine = TEXT("自由漫游  ·  主线进度已保留");
        Goal = Pin;
        return;
    }

    // 走到站外时 StationPath 在这一帧失效，立刻接上校门指引。
    if (StationPath >= 0)
        GuideStationExit(f);
    if (StationPath < 0) {
        if (Page == ENLPage::Inspection)
            return;
        if (bAutoExit) {
            bAutoExit = false;
            AutoLastIndex = -1;
            Note(TEXT("已到达街面，可以自由行动了。"));
        }
        if (bSandbox) {
            QuestLine = TEXT("自由漫游  ·  主线进度已保留");
            Goal = Pin;
            return;
        }
        GuideArrival(f);
    }
    if (Pin.IsSet && StationPath < 0 && !pass.inside()) {
        Goal = Pin;
        if (TrackedBike >= 0)
            QuestLine = bFoundBike ? TEXT("车就在旁边，按 F 使用") : TEXT("找车  ·  ") + Pin.Label;
        else if (Pin.ParkingPost < 0)
            QuestLine = TEXT("前往") + Pin.Label;
    }
}
