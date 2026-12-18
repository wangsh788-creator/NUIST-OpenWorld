#include "NingliuMode.h"

void ANingliuMode::DamageStep(double dt) {
    const int first = BreakView.Count();
    if (first == 0 && Damage.sites.empty())
        return;
    BreakView.Sync(*this, dt);
    for (int i = first; i < BreakView.Count(); ++i) {
        const auto& s = Damage.sites[i];
        const bool tree = s.kind == nl::ImpactKind::Tree;
        const bool rail = s.kind == nl::ImpactKind::Fence;
        const bool glass = BreakView.Glass(i);
        const TCHAR* title = s.form == nl::BreakSite::Collapse ? TEXT("楼体坍塌")
                             : s.raised  ? TEXT("高层外墙破裂")
                             : tree        ? TEXT("树干折断")
                             : rail      ? TEXT("围栏撞开")
                             : glass     ? TEXT("玻璃碎裂，墙体坍塌")
                             : s.through ? TEXT("墙面撞穿")
                                         : TEXT("墙体局部坍塌");
        const auto cue = tree    ? nl::BreakCue::Timber
                         : rail  ? nl::BreakCue::Metal
                         : glass ? nl::BreakCue::Glass
                                 : nl::BreakCue::Masonry;
        Scene.BreakSound(cue, s.speed, SoundVolume, uint32(s.index));
        if (!bSandbox)
            Sim->skytime = std::fmod(Sim->skytime + 3.0, 1440.0);
        RepairIndex = i;
        const FString suffix =
            bSandbox ? TEXT("  ·  End 修复现场") : TEXT("  ·  事故登记用时 3 分钟  ·  End 报修");
        Note(FString(title) + suffix, 4.6);
    }
}

bool ANingliuMode::MayRepair() const {
    if (!Sim || Kit.mounted() || Damage.sites.empty() || bRide || Flight.flying || Bikes.toss.active() || Record.pending() ||
        Line.state.aboard || Court.active() || Sports.active() || Track.active() || Action.drill.active() ||
        School.active())
        return false;
    return Sim->mayRepair();
}

int ANingliuMode::RepairVehicle() const {
    if (!Sim || Damage.sites.empty())
        return -1;
    for (int id = 0; id < int(Sim->cars.size()); ++id) {
        const auto& car = Sim->cars[id];
        const double r = car.halfWidth();
        if (City.repairOverlap(car.pose, r, car.halfLength() - r, car.height()))
            return id;
    }
    return -1;
}

int ANingliuMode::RepairType(int i) const {
    const auto& s = Damage.sites[i];
    return s.kind == nl::ImpactKind::Tree    ? 0
           : BreakView.Glass(i)              ? 1
           : s.kind == nl::ImpactKind::Fence ? 3
                                             : 2;
}

FString ANingliuMode::RepairPlace(int i) const {
    const auto p = Damage.sites[i].point;
    const auto hall = nl::hall::local(p);
    if (std::abs(hall.x) < 38.5 && hall.z >= -62.0 && hall.z <= 66.0)
        return hall.z >= 26.0 ? TEXT("东苑体育馆 · 训练馆") : TEXT("东苑体育馆 · 主馆");
    double best = 270.0 * 270.0;
    FString name;
    for (const auto& label : City.labels) {
        const double d = (label.p - p).size2();
        if (d < best && !label.name.empty()) {
            best = d;
            name = UTF8_TO_TCHAR(label.name.c_str());
        }
    }
    return name.IsEmpty() ? FString(TEXT("校园周边")) : name + TEXT("附近");
}

void ANingliuMode::RepairAction(int code) {
    if (!bGameStarted || !Sim)
        return;
    if (code == nl::ui::Repairs || code == nl::ui::RepairAll) {
        RepairSite();
        return;
    }
    if (Page != ENLPage::Repairs)
        return;
    const int n = int(Damage.sites.size());
    if (!n || code == nl::ui::CloseRepairs) {
        Open(Previous == ENLPage::Pause ? ENLPage::Pause : ENLPage::Play);
        return;
    }
    if (code == nl::ui::PreviousRepair || code == nl::ui::NextRepair) {
        RepairIndex = (RepairIndex + (code == nl::ui::PreviousRepair ? -1 : 1) + n) % n;
        return;
    }
    if (code == nl::ui::LocateRepair) {
        const auto& s = Damage.sites[RepairIndex];
        ClearPin();
        Pin = {s.point + s.normal * 3.25, FString(TEXT("维修地点  ·  ")) + RepairPlace(RepairIndex), s.base,
               true};
        Open(ENLPage::Map);
        MapCenter = s.point;
        MapSize = 605.0;
        return;
    }
    if (code == nl::ui::ShowObstruction) {
        const int id = RepairVehicle();
        if (id < 0)
            return;
        const auto& car = Sim->cars[id];
        ClearPin();
        Pin = {car.pose.p, TEXT("维修范围内的车辆"), car.pose.h, true};
        Open(ENLPage::Map);
        MapCenter = car.pose.p;
        MapSize = 545.0;
    }
}

void ANingliuMode::RepairSite() {
    if (Damage.sites.empty()) {
        Note(TEXT("校园内暂无损坏。"), 2.0);
        return;
    }
    if (Page != ENLPage::Repairs) {
        ToastTime = 0.0;
        RepairIndex = int(Damage.sites.size()) - 1;
        Open(ENLPage::Repairs);
        return;
    }
    if (!MayRepair())
        return;
    if (Pin.Label.StartsWith(TEXT("维修地点")) || Pin.Label == TEXT("维修范围内的车辆"))
        ClearPin();
    BreakView.Clear(*this);
    Damage.clear();
    Kit.clearEffects();
    Scene.StopBreakSounds();
    RepairIndex = 0;
    Bump.reset();
    Open(ENLPage::Play);
    Scene.Sound(TEXT("stamp"), SoundVolume * 0.52);
    Note(TEXT("现场已清理  ·  树木、围栏和建筑已修复"), 3.0);
    if (!bSandbox)
        Save(false);
}
