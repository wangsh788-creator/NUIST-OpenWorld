#include "NingliuMode.h"
#include "FrameInput.h"
#include "GameFramework/PlayerController.h"

#include "BusAction.inl"
#include "JourneyPostures.inl"
#include "ContactActions.inl"
#include "FieldActions.inl"
#include "HandbookActions.inl"

bool ANingliuMode::BagVisibleAllowed() const {
    return bGameStarted && Sim && Sim->driving < 0 && !bRide && !Line.state.aboard && !Sim->inWater &&
           !Flight.flying && !Action.posing() && !Action.drill.active() && !Record.pending() &&
           !Bikes.toss.active() && !Court.active() && !Sports.active() && !Bump.active() &&
           !Sim->posture.active() && (!School.active() || School.seat < 0) && !bPausedStory &&
           Page != ENLPage::Home && Page != ENLPage::Profile && Page != ENLPage::Inspection &&
           (Page != ENLPage::Photo || Portrait());
}

void ANingliuMode::QuickItem(int Code) {
    if (nl::BagSession::quickAction(Code, Bag)) {
        const FString name = UTF8_TO_TCHAR(nl::CampusBag::card(Bag.item()).name);
        Note(!Bag.showing()         ? TEXT("已收起  ·  ") + name
             : !BagVisibleAllowed() ? name + TEXT("  ·  恢复步行后显示")
                                    : name + FString(Bag.mode() == 1 ? TEXT("  ·  手持") : TEXT("  ·  背负")),
             1.7);
        if (!bSandbox && !Save(false))
            Note(TEXT("穿戴已生效。写入旅程失败，请按 F6 重试。"), 4.0);
    } else
        Note(TEXT("按 F3 打开随身物品，选择一件穿戴。"), 2.4);
}

void ANingliuMode::ReadInput(double Dt, nl::Commands& Cmd) {
    Gesture = {};
    Kit.input = {};
    if (Kit.active())
        Cmd.view = ViewYaw;
    bCourtHeld = bCourtTap = false;
    SportKeys = {};
    auto* Controller = PC();
    if (!Controller || bTest || bInputName || KeyDelay > 0)
        return;
#include "HandbookRelease.inl"
    const bool shiftHeld = hold(EKeys::LeftShift) || hold(EKeys::RightShift);
    auto axis = [&](FKey Plus, FKey Minus) {
        return (hold(Plus) ? 1.0 : 0.0) - (hold(Minus) ? 1.0 : 0.0);
    };
    const bool confirm = press(EKeys::Enter), back = press(EKeys::Escape) || press(EKeys::BackSpace);
    const bool up = press(EKeys::Up) || press(EKeys::W), down = press(EKeys::Down) || press(EKeys::S);
    const bool prev = press(EKeys::Left) || press(EKeys::A), next = press(EKeys::Right) || press(EKeys::D);
    const int scroll = (press(EKeys::MouseScrollUp) ? 1 : 0) - (press(EKeys::MouseScrollDown) ? 1 : 0);
    const bool click = press(EKeys::LeftMouseButton);
#include "HandbookKeys.inl"
    if (press(EKeys::F11)) {
        ToggleScreen();
        return;
    }
    if (press(EKeys::F10)) {
        Act(nl::ui::QuitGame);
        return;
    }
    const FNLInputFrame Keys{press, hold, axis, shiftHeld, confirm, back, up, down, prev, next, scroll, click};

    // 翻越、谈话和抛车各自接管一帧，不能把同一次按键再传给步行或骑行。
    if (Page == ENLPage::Play) {
        if (Sim && (Sim->traversal.active() || Sim->traversal.armed))
            return ReadTraversalKeys(Keys, Cmd);
        if (Record.pending())
            return ReadMeetingKeys(Keys, Cmd, Dt);
        if (Bikes.toss.active())
            return ReadTossKeys(Keys);
    }

    if ((Page == ENLPage::Play || Page == ENLPage::Phone) && press(EKeys::Equals))
        return OpenSemester();
    if ((Page == ENLPage::Play || Page == ENLPage::Phone) && press(EKeys::F3)) {
        Act(nl::ui::Bag);
        return;
    }
    if (Page == ENLPage::Play) {
        if (const int shortcut = Keys.bagShortcut(); shortcut >= 0)
            return QuickItem(shortcut);
    }
    if (!Kit.active()) {
#include "BusKeys.inl"
    }
    if (bSandbox && bGameStarted && Page != ENLPage::Semester && Page != ENLPage::Photo && Page != ENLPage::Bag &&
        Page != ENLPage::Postures && Page != ENLPage::Contacts && Page != ENLPage::Observation &&
        press(EKeys::Q)) {
        if (Page == ENLPage::Roam)
            Open(ENLPage::Play);
        else
            FreeAction(nl::ui::Roam);
        return;
    }
    if (Page != ENLPage::Play && Page != ENLPage::Photo) {
        float px = 0, py = 0;
        if (Controller->GetMousePosition(px, py)) {
            LastCursor = Cursor;
            Cursor = FVector2D(px, py);
        }
        Hover = -1;
        for (const auto& Zone : Clicks)
            if (Cursor.X >= Zone.Pos.X && Cursor.Y >= Zone.Pos.Y && Cursor.X <= Zone.Pos.X + Zone.Size.X &&
                Cursor.Y <= Zone.Pos.Y + Zone.Size.Y)
                Hover = Zone.Value;
        if (click && Hover >= 0) {
            Act(Hover, shiftHeld);
            return;
        }
        if (Page == ENLPage::Story)
            return ReadStoryKeys(Keys);
        if ((Page == ENLPage::Phone || Page == ENLPage::Map) && StoryLive() && press(EKeys::B)) {
            StoryAction(nl::ui::Letters);
            return;
        }
        if (Page == ENLPage::Repairs)
            return ReadRepairKeys(Keys);
#include "PostureMenuKeys.inl"
#include "ContactKeys.inl"
        if (Page == ENLPage::Observation && press(EKeys::F5)) {
            Sandbox();
            return;
        }
#include "FieldKeys.inl"
        return ReadMenuKeys(Keys, Dt);
    }

    float dx = 0, dy = 0;
    Controller->GetInputMouseDelta(dx, dy);
    dx += float(axis(EKeys::Right, EKeys::Left) * Dt * 710);
    dy += float(axis(EKeys::Up, EKeys::Down) * Dt * 560);
    TurnView(dx, dy, Dt);
    if (Page == ENLPage::Photo)
        return ReadPhotoKeys(Keys);

    if (back) {
        Open(ENLPage::Pause);
        return;
    }
    if (press(EKeys::M)) {
        Open(ENLPage::Map);
        return;
    }
    if (press(EKeys::I)) {
        JournalAction(nl::ui::Journal);
        return;
    }
    if (press(EKeys::Tab)) {
        Open(ENLPage::Phone);
        return;
    }
    if (press(EKeys::F5)) {
        Sandbox();
        return;
    }
    if (StoryLive() && press(EKeys::B)) {
        StoryAction(nl::ui::Letters);
        return;
    }
    if (bSandbox && ReadKitKeys(Keys, Cmd))
        return;
#include "PosturePlayKeys.inl"
    ReadPlayKeys(Keys, Cmd);
}

void ANingliuMode::NextRailCamera() {
    CameraStyle = (CameraStyle + 1) % 3;
    RailPan = 0.0;
    RailPitch = 0.04;
    bRailManual = true;
}

// Mouse deltas already integrate motion over the frame. Arrow input is
// converted to the same units once before reaching this point.
void ANingliuMode::TurnView(double Dx, double Dy, double Dt) {
    const double gain = 0.00765 * (LookPercent * 0.01) * (Page == ENLPage::Photo ? 0.62 : 1.0 - Kit.zoom * .48);
    if (std::abs(Dx) + std::abs(Dy) > 0.1)
        ViewIdle = 0.0;
    else
        ViewIdle += Dt;
    if (Portrait()) {
        PortraitYaw = nl::turn(PortraitYaw + Dx * gain);
        PortraitPitch = nl::clamp(PortraitPitch + Dy * gain, -1.32, 0.49);
    } else if (bRide) {
        if (!bRailManual && (Dx != 0.0 || Dy != 0.0)) {
            // Bake in the previous frame's angle once, even on a vertical drag.
            RailPan = CabinPan();
            bRailManual = true;
        }
        RailPan = nl::turn(RailPan + Dx * gain);
        RailPitch = nl::clamp(RailPitch + Dy * gain, -1.22, 1.21);
    } else {
        ViewYaw = nl::turn(ViewYaw + Dx * gain);
        ViewPitch = nl::clamp(ViewPitch + Dy * gain, -1.28, 1.18);
    }
}
