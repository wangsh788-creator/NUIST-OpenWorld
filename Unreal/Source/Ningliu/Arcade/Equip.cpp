#include "NingliuMode.h"
#include "Input/FrameInput.h"
#include "PeopleSweep.h"

void ANingliuMode::ResolveKitContacts() {
    bool dispatched = false;
    for (const auto& hit : Kit.touches) {
        const auto& who = hit.who;
        bool mobile = false;
        if (Life && (who.role == nl::Role::Student || who.role == nl::Role::Rider)) {
            for (auto& npc : Life->actors) {
                if (npc.id != who.id || !nl::people::target(npc.kind))
                    continue;
                if (!npc.reaction.active)
                    nl::people::launch(npc, hit.direction, hit.direction * hit.impulse, {});
                mobile = true;
                break;
            }
        }
        if (!mobile) {
            // A guard or a story character keeps their station after recovering.
            auto& list = Action.responses;
            std::erase_if(list, [&](const nl::Reaction& r) { return r.key == who.key(); });
            list.push_back({who.key(), 0, nl::turn(hit.direction.yaw() + nl::halfTurn), who.id & 1u ? -1. : 1.,
                            1, hit.impulse > 4.5 && !who.seated()});
        }
        dispatched |= Response.dispatch(*Sim, School, Action, who, ViewYaw);
    }
    Scene.Sound(TEXT("touch"), .42 * SoundVolume);
    if (dispatched)
        Scene.Sound(TEXT("message"), .33 * SoundVolume, .88);
    Kit.touches.clear();
}

void ANingliuMode::StoreKit() {
    if (Kit.active()) {
        bFirst = Kit.oldFirst;
        bViewSet = false;
        Kit.select(nl::Gear::Empty, ViewYaw);
    }
    Kit.clearEffects();
}

void ANingliuMode::Equip(nl::Gear item) {
    if (!bSandbox || !Sim || !Sim->unrestricted || !bGameStarted ||
        (Page != ENLPage::Play && Page != ENLPage::Roam))
        return;
    using Gear = nl::Gear;
    if (item == Kit.gear)
        item = Gear::Empty;
    const bool mounted = item == Gear::Tank || item == Gear::Heli;
    const bool oldFirst = Kit.active() ? Kit.oldFirst : bFirst;
    auto p = bRide ? Train->car() : Sim->focus();
    if (School.active())
        p = School.building().outside(2.0);
    p.ang = ViewYaw;
    if (bRide)
        p.h = .06;
    const bool onFoot = !Kit.mounted() && !Flight.flying && !bRide && !School.active() && !Line.state.aboard &&
                        Sim->driving < 0 && !Sim->inWater && !Sim->posture.active() && !Track.active() &&
                        !Court.active() && !Sports.active() && !Action.drill.active();
    if (mounted) {
        nl::Pose arrival;
        if (!nl::Rig::find(*Sim, p, item == Gear::Heli, arrival)) {
            Note(TEXT("这里太窄，请到空旷路面再试。"), 2.3);
            return;
        }
        FreeWarp(arrival, -1, true);
        Flight.reset();
        Sim->place(arrival.p, arrival.ang, arrival.h);
        Sim->onFloor = item == Gear::Tank;
        ViewPitch = item == Gear::Tank ? -.13 : -.23;
        ViewYaw = arrival.ang;
    } else if (!onFoot) {
        p.h = City.ground(p.p).h;
        FreeWarp(p, -1);
        if (Flight.flying || Sim->inWater) {
            Note(TEXT("下方没有合适的落脚点，请飞到路面上方。"), 2.8);
            return;
        }
        ViewPitch = -.062;
    } else {
        if (Page != ENLPage::Play)
            Open(ENLPage::Play);
        if (!Kit.active())
            ViewPitch = nl::clamp(ViewPitch, -.09, .19);
        CancelBus();
    }
    bAutoExit = false;
    Action.stop();
    Gesture = {};
    Sim->posture.reset();
    Bump.reset();
    bViewSet = false;
    Kit.select(item, ViewYaw);
    Kit.oldFirst = oldFirst;
    bFirst = Kit.active() ? !mounted : oldFirst;
    if (!Kit.active()) {
        Kit.kites.clear();
        Kit.contest = 0;
        Note(TEXT("已恢复步行  ·  Q 漫游面板"), 1.5);
        return;
    }
    Kit.camera(*Sim, ViewYaw, ViewPitch);
    if (!bGuide)
        Note(Kit.heli()   ? TEXT("空格上升   Ctrl 下降   鼠标转向   A / D 侧飞")
             : Kit.tank() ? TEXT("W / S 前进倒车   A / D 转向   鼠标控制炮塔")
                          : TEXT("左键开火   右键瞄准   R 换弹   G 开始浮靶挑战"),
             2.7);
    Scene.Sound(TEXT("start"), .32 * SoundVolume, mounted ? .87 : 1.49);
}

bool ANingliuMode::ReadKitKeys(const FNLInputFrame& keys, nl::Commands& cmd) {
    if (const int code = keys.kitShortcut(); code >= 0) {
        FreeAction(code);
        cmd.view = ViewYaw;
        return true;
    }
    if (!Kit.active())
        return false;
    if (ReadFreeKeys(keys))
        return true;
    if (keys.press(EKeys::F) || keys.press(EKeys::E)) {
        Equip(nl::Gear::Empty);
        return true;
    }
    if (keys.press(EKeys::F2))
        bHUD = !bHUD;
    if (keys.press(EKeys::P)) {
        Act(nl::ui::Camera);
        return true;
    }
    if (keys.press(EKeys::End)) {
        if (Kit.mounted())
            Note(TEXT("按 F 离开载具，走到空地后按 End 修复。"), 2.4);
        else
            RepairSite();
        return true;
    }
    if (keys.press(EKeys::G)) {
        const bool stop = Kit.contest > 0;
        Kit.challenge(*Sim);
        Note(stop              ? TEXT("浮靶挑战已结束")
             : Kit.contest > 0 ? TEXT("45 秒浮靶挑战  ·  每击中一枚得 100 分")
                               : TEXT("前方空间不足，面向开阔处再按 G。"),
             2.2);
    }
    if (Kit.mounted() && keys.press(EKeys::V))
        Kit.scope = !Kit.scope;
    keys.movement(cmd, ViewYaw);
    cmd.jump = !Kit.mounted() && keys.press(EKeys::SpaceBar);
    cmd.brake = Kit.tank() && keys.hold(EKeys::SpaceBar);
    Kit.input = {keys.click, keys.hold(EKeys::LeftMouseButton), keys.hold(EKeys::RightMouseButton),
                 keys.press(EKeys::R),
                 (keys.hold(EKeys::SpaceBar) ? 1.0 : 0.0) -
                     (keys.hold(EKeys::LeftControl) || keys.hold(EKeys::RightControl) ? 1.0 : 0.0)};
    return true;
}
