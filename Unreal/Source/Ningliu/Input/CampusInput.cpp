#include "NingliuMode.h"
#include "CampusFrames.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "InputCoreTypes.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealClient.h"

namespace {
double WrapHour(double Minutes) {
    return std::fmod(Minutes + 1440.0, 1440.0);
}
}

#include "BusAction.inl"
#include "JourneyPostures.inl"
#include "ContactActions.inl"
#include "FieldActions.inl"
#include "HandbookActions.inl"

bool ANingliuMode::CanPortrait() const {
    return bGameStarted && Sim && !bPausedStory && !bRide && !Line.state.aboard && Sim->driving < 0 &&
           !Flight.flying && !Record.pending() && !Bikes.toss.active() && !Sim->inWater &&
           !Action.drill.active() && !Sports.active() && Sim->onFloor &&
           (!School.active() || (School.seat < 0 && School.between < 0));
}

void ANingliuMode::BeginPortrait(bool Enabled) {
    PortraitFriends.clear();
    PortraitHint.Reset();
    bPortrait = Enabled && CanPortrait();
    if (bPortrait) {
        PortraitYaw = nl::turn(Sim->player.ang + nl::halfTurn - 0.27);
        PortraitPitch = -0.084;
    }
    bViewSet = false;
}

bool ANingliuMode::CanPhotoStreet() const {
    return Page == ENLPage::Photo && Sim && Life && !bPausedStory && !bRide && !School.active() &&
           !Line.state.aboard && !Sim->metro.inside() && !Record.inside();
}

void ANingliuMode::TogglePhotoStreet() {
    if (CanPhotoStreet() && !bPhotoDelay)
        bQuietPhoto = !bQuietPhoto;
}

bool ANingliuMode::CanFrameFriends() const {
    return Page == ENLPage::Photo && !bPhotoDelay && CanPortrait() && !School.active() &&
           !Sim->metro.inside() && !Sim->metro.live() && !Court.active() && !Track.active() && !Record.inside();
}

void ANingliuMode::SelectCompany(int pick) {
    if (!CanFrameFriends() || pick < 0 || pick > 4)
        return;
    const auto next = PortraitFriends.choice == pick ? 0 : pick;
    const auto result = PortraitFriends.arrange(next, *Sim, Contacts, bSandbox);
    PortraitHint.Reset();
    using Result07 = nl::CompanionFrame::Result;
    if (result == Result07::Locked) {
        PortraitHint = pick == 4 ? TEXT("每位室友各完成一次邀约，就能拍四人照。")
                                 : FString::Printf(TEXT("先和%s完成一次邀约，或在自由漫游里合拍。"),
                                                   UTF8_TO_TCHAR(nl::CampusContacts::profile(pick - 1).name));
        return;
    }
    if (result != Result07::Ok) {
        PortraitHint = TEXT("这里站不下，去开阔的平地再试。");
        return;
    }
    bPortrait = true;
    bViewSet = false;
    PortraitYaw = nl::turn(Sim->player.ang + nl::halfTurn - 0.055);
    PortraitPitch = -0.066;
    PhotoFov = next == 4 ? 64.0 : 59.0;
}

bool ANingliuMode::BagVisibleAllowed() const {
    return bGameStarted && Sim && Sim->driving < 0 && !bRide && !Line.state.aboard && !Sim->inWater &&
           !Flight.flying && !Action.posing() && !Action.drill.active() && !Record.pending() &&
           !Bikes.toss.active() && !Court.active() && !Sports.active() && !Bump.active() &&
           !Sim->posture.active() && (!School.active() || School.seat < 0) && !bPausedStory &&
           Page != ENLPage::Home && Page != ENLPage::Profile && Page != ENLPage::Inspection &&
           (Page != ENLPage::Photo || Portrait());
}

void ANingliuMode::Act(int Code, bool FineLook) {
    if (Code == nl::ui::Handbook || Page == ENLPage::Help) {
        ManualAction(Code);
        return;
    }
    if (Code >= nl::ui::Letters && Code < 1720) {
        StoryAction(Code);
        return;
    }
    if (Code >= nl::ui::Repairs && Code <= nl::ui::ShowObstruction) {
        RepairAction(Code);
        return;
    }
    if (Code >= nl::ui::Contacts && Code <= 825) {
        ContactAction(Code);
        return;
    }
    if (Code >= nl::ui::Observation && Code <= 889) {
        ObserveAction(Code);
        return;
    }
    if (Code >= nl::ui::Postures && Code <= 954) {
        PostureAction(Code);
        return;
    }
    if (nl::busui::code(Code)) {
        BusAction(Code);
        return;
    }
    if (Code == nl::ui::Bag && bGameStarted) {
        ToastTime = 0.0;
        BagUI.open(Bag);
        Open(ENLPage::Bag);
        return;
    }
    if (Code > nl::ui::Bag && Code < nl::ui::Postures && Page == ENLPage::Bag) {
        const auto result = BagUI.act(Code, Bag);
        if (result == nl::BagAction::Ignored)
            return;
        ToastTime = 0.0;
        Clicks.Reset();
        if (result == nl::BagAction::Close) {
            Open(ENLPage::Play);
            return;
        }
        if (result == nl::BagAction::Save) {
            Scene.Sound(TEXT("message"), 0.19 * SoundVolume, 1.15);
            if (!bSandbox && !Save(false))
                Note(TEXT("穿戴已生效。写入旅程失败，请按 F6 重试。"), 4.0);
        }
        return;
    }
    if (Code >= nl::ui::FirstLessonAnswer && Code <= 713) {
        LessonAction(Code);
        return;
    }
    if (Code >= nl::ui::Journal && Code < 640) {
        JournalAction(Code);
        return;
    }
    if (Code >= nl::ui::LookSlower && Code <= nl::ui::ResetLook && Page == ENLPage::Pause) {
        const int step = FineLook ? 5 : 25;
        AdjustLook(Code == nl::ui::LookSlower ? -step : Code == nl::ui::LookFaster ? step : 0);
        return;
    }
    if (Code >= nl::ui::FirstBuilding && Code < nl::ui::Journal) {
        SchoolAction(Code);
        return;
    }
    if (Code >= nl::ui::Roam && Code < nl::ui::FirstBuilding) {
        FreeAction(Code);
        return;
    }
    if (Code == nl::ui::NewProfile) {
        Person = FNLStudent{};
        bGameStarted = false;
        Open(ENLPage::Profile);
    }
    if (Code == nl::ui::ContinueJourney) {
        if (!Resume())
            Note(TEXT("暂时没有可以读取的旅程。"));
    }
    if (Code == nl::ui::QuitGame) {
        if (!bTest) {
            if (!bSandbox && bGameStarted)
                Save(false);
            UKismetSystemLibrary::QuitGame(this, PC(), EQuitPreference::Quit, false);
        }
    }
    if (Code == nl::ui::ResumePlay)
        Open(ENLPage::Play);
    if (Code == nl::ui::ConfirmInspection) {
        Inspect(true);
        return;
    }
    if (Code == nl::ui::RushGate) {
        RushGate();
        return;
    }
    if (Code == nl::ui::GateChallenge) {
        GateChallenge();
        return;
    }
    if (Code == nl::ui::ParkByGate) {
        ParkByGate();
        return;
    }
    if (Code == nl::ui::TransitCard) {
        ToastTime = 0;
        Open(ENLPage::TransitCard);
        return;
    }
    if (Code == nl::ui::TopUp && Page == ENLPage::TransitCard) {
        const int outstanding = Sim->metro.arrears;
        const int amount = Sim->metro.topUp();
        if (amount > 0) {
            Scene.Sound(TEXT("message"), 0.25 * SoundVolume);
            if (outstanding > 0)
                Note(FString::Printf(TEXT("已充值 %d 元，抵扣待补票款 %d 元。"), amount,
                                     outstanding - Sim->metro.arrears),
                     2.8);
            else
                Note(FString::Printf(TEXT("游戏余额已增加 %d 元。"), amount), 2.0);
            if (!bSandbox)
                Save(false);
        } else
            Note(TEXT("交通卡已达游戏余额上限。"), 2.0);
        return;
    }
    if (Code == nl::ui::TapFare && Page == ENLPage::TransitCard && !bRide && Sim->driving < 0 &&
        City.gateAt(Sim->player) >= 0) {
        Open(ENLPage::Play);
        TapFare();
        return;
    }
    if (Code == nl::ui::OpenMap)
        Open(ENLPage::Map);
    if (Code == nl::ui::Phone)
        Open(ENLPage::Phone);
    if (Code == nl::ui::SaveAndGoHome) {
        if (!bSandbox && bGameStarted)
            Save(false);
        bGameStarted = false;
        bSandbox = false;
        Open(ENLPage::Home);
    }
    if (Code == nl::ui::BeginJourney) {
        BeginJourney(false);
        return;
    }
    if (Code == nl::ui::CancelRestart && bConfirmJourney) {
        bConfirmJourney = false;
        ConfirmMessage.Reset();
        Clicks.Reset();
        return;
    }
    if (Code == nl::ui::ConfirmRestart && bConfirmJourney) {
        BeginJourney(true);
        return;
    }
    if (Code == nl::ui::Title)
        Open(ENLPage::Home);
    if (Code == nl::ui::Camera) {
        PhotoProblem.Reset();
        bPausedStory = CanMeetFriends();
        PhotoFov = bPausedStory ? 61 : 62;
        Open(ENLPage::Photo);
        BeginPortrait(Sim->posture.active());
    }
    if (Code == nl::ui::SaveJourney)
        Save(true);
    if (Code == nl::ui::ToggleSandbox)
        Sandbox();
    if (Code == nl::ui::NextWeather) {
        if (!bSandbox) {
            Sandbox();
            if (!bSandbox)
                return;
        }
        WeatherMode = (WeatherMode + 1) % 4;
        Scene.Sound(TEXT("message"), 0.085 * SoundVolume);
    }
    if (Code == nl::ui::TwoHoursLater) {
        if (bSandbox)
            Sim->skytime = WrapHour(Sim->skytime + 120);
    }
    if (Code == nl::ui::TwoHoursEarlier) {
        if (bSandbox)
            Sim->skytime = WrapHour(Sim->skytime - 120);
    }
    if (Code == nl::ui::NextQuality) {
        Quality = (Quality + 1) % 3;
        Scene.Quality(Quality);
    }
    if (Code == nl::ui::NextVolume) {
        SoundVolume += 0.25;
        if (SoundVolume > 1.01)
            SoundVolume = 0;
        Scene.Sound(TEXT("message"), 0.52 * SoundVolume);
    }
    if (Code == nl::ui::ToggleMusic) {
        bMusic = !bMusic;
    }
    if (Code == nl::ui::Album)
        Open(ENLPage::Album);
    if (Code == nl::ui::ToggleFullscreen)
        ToggleScreen();
    if (Code == nl::ui::ClearMarker) {
        ClearPin();
        Note(TEXT("已清除目的地。"));
    }
    if (Code == nl::ui::TeleportToMarker) {
        if (NeedsExit())
            return;
        if (!bSandbox) {
            Note(TEXT("自由漫游中可以传送。按 F5 切换。"));
            return;
        }
        if (!Pin.IsSet) {
            Note(TEXT("先在地图上点选目的地。"));
            return;
        }
        const bool fly = Flight.flying;
        const auto from = Sim->focus();
        const int vehicle = bCarry ? Sim->driving : -1;
        nl::Pose target = {Pin.Location, fly ? from.h : Pin.Height, ViewYaw};
        FreeWarp(target, vehicle, fly);
        ClearPin();
        Note(Flight.flying  ? TEXT("已飞抵标记处  ·  Z 落地")
             : vehicle >= 0 ? TEXT("已携带载具抵达")
                            : TEXT("已到达标记附近"),
             2.2);
    }
    if (Code == nl::ui::ToggleGuide) {
        bGuide = !bGuide;
    }
    if (Code == nl::ui::PauseClock) {
        if (bSandbox)
            Sim->clockRate = Sim->clockRate > 0 ? 0 : 0.1;
    }
    if (Code == nl::ui::PreviousPhoto)
        SelectPhoto(AlbumIndex - 1);
    if (Code == nl::ui::NextPhoto)
        SelectPhoto(AlbumIndex + 1);
    if (Code == nl::ui::LeaveSandbox && bSandbox)
        Sandbox();
    if (Code == nl::ui::StartRoaming) {
        // From the title, roam without writing or replacing either story save.
        bGameStarted = false;
        Start(true);
        StoryBackup.Empty();
        EnableFreedom();
        SendTo({-1171.4, 464.45}, -1.37);
        Note(TEXT("自由漫游  ·  Q 漫游面板    Z 自由飞行    M 传送    F5 返回旅程"), 6.2);
    }
    if (Code == nl::ui::LeaveTrain) {
        Open(ENLPage::Play);
        if (bRide)
            Interact();
    }
    if (Code == nl::ui::MarkAtCursor) {
        if (TrackingRecovery() && CanPauseRecovery())
            TrackRecovery(false);
        ClearPin();
        auto w = MapCursor;
        Pin = {w, TEXT("自选地点"), 0.05, true};
        double best = MapSize * 0.019;
        for (const auto& p : City.labels) {
            if (p.kind == "commons" && MapSize > 920.0)
                continue;
            double d = (p.p - w).len();
            if (d < best) {
                best = d;
                Pin = {p.p, FString(UTF8_TO_TCHAR(p.name.c_str())),
                       p.kind == "tunnel" ? City.ground(p.p, -4.4).h : 0.05, true};
            }
        }
        // A name points to the playable door. An exact click on a door wins
        // over a nearby label, even when dormitories are close together.
        int named = -1, nearest = -1;
        double gap = std::min(22.0, MapSize * 0.018);
        for (int i = 0; i < nl::planSites; ++i) {
            if (Pin.Label == SchoolName(i))
                named = i;
            const double d = (nl::teachingSite(i).outside().p - w).len();
            if (d < gap && (!nl::commons::valid(i) || d < 6.0)) {
                gap = d;
                nearest = i;
            }
        }
        const int dest = (named < 0 || (nearest >= 0 && gap < 1.25 && best > gap)) ? nearest : named;
        if (dest >= 0) {
            const auto at = nl::teachingSite(dest).outside();
            Pin = {at.p, SchoolName(dest), at.h, true};
        }
        if ((Pin.Location - nl::feng::origin).size2() < 135.0 * 135.0)
            Pin.Height = City.ground(Pin.Location).h;
        Note(FString(TEXT("目的地  ·  ")) + Pin.Label, 1.65);
    }
    if (Code == nl::ui::CloseMap)
        Open(ENLPage::Play);
    if (Code == nl::ui::SpawnCar) {
        if (bSandbox)
            NewCar(0);
    }
    if (Code == nl::ui::SpawnBus) {
        if (bSandbox)
            NewCar(1);
    }
    if (Code == nl::ui::SpawnBike) {
        if (bSandbox)
            NewCar(2);
    }
    if (Code == nl::ui::ToggleHUD) {
        bHUD = !bHUD;
    }
    if (Code == nl::ui::Pause)
        Open(ENLPage::Pause);
    if (Code == nl::ui::CloseAlbum) {
        if (Page == ENLPage::Album) {
            if (bJournalAlbum)
                JournalAction(nl::ui::Journal);
            else
                Open(ENLPage::Phone);
        } else
            Open(ENLPage::Play);
    }
    if (Code >= nl::ui::Bikes && Code <= nl::ui::RecoveryMap)
        BikeAction(Code);
    if (Code >= nl::ui::ProfileNext && Code < 108)
        Profile(Code - nl::ui::ProfileNext, 1);
    if (Code >= nl::ui::ProfilePrevious && Code < 118)
        Profile(Code - nl::ui::ProfilePrevious, -1);
    if (Code >= nl::ui::FirstDestination && Code < 222)
        Teleport(Code - nl::ui::FirstDestination);
    if (Code >= nl::ui::FirstShortcut && Code < 310) {
        ClearPin();
        Teleport(Code - nl::ui::FirstShortcut);
    }
}

void ANingliuMode::ReadInput(double Dt, nl::Commands& Cmd) {
    Gesture = {};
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
    if (Page == ENLPage::Play && Sim && (Sim->traversal.active() || Sim->traversal.armed)) {
        if (back) {
            Open(ENLPage::Pause);
            return;
        }
        if (press(EKeys::F5)) {
            Sandbox();
            return;
        }
        if (press(EKeys::F6)) {
            Save(true);
            return;
        }
        if (press(EKeys::F2))
            bHUD = !bHUD;
        if (press(EKeys::V)) {
            bFirst = !bFirst;
            bViewSet = false;
        }
        Cmd.view = ViewYaw;
        Cmd.jumpHeld = hold(EKeys::SpaceBar);
        Cmd.allowTraversal = true;
        if (Sim->traversal.armed) {
            Cmd.throttle = axis(EKeys::W, EKeys::S);
            Cmd.steer = axis(EKeys::D, EKeys::A);
            Cmd.sprint = shiftHeld;
        }
        return;
    }
    if (Page == ENLPage::Play && Record.pending()) {
        if (press(EKeys::F5)) {
            Sandbox();
            return;
        }
        if (press(EKeys::F6)) {
            Save(true);
            return;
        }
        if (press(EKeys::F2))
            bHUD = !bHUD;
        Cmd.throttle = axis(EKeys::W, EKeys::S);
        Cmd.steer = axis(EKeys::D, EKeys::A);
        if (press(EKeys::F) || confirm || click)
            MeetInput(true, Dt);
        return;
    }
    if (Page == ENLPage::Play && Bikes.toss.active()) {
        if (press(EKeys::F5)) {
            Sandbox();
            return;
        }
        if (press(EKeys::F2))
            bHUD = !bHUD;
        if (!Bikes.toss.released) {
            if (back || press(EKeys::RightMouseButton)) {
                Bikes.toss = {};
                Note(TEXT("已放下车。"), 1.35);
                return;
            }
            if (!hold(EKeys::G))
                LiftBike(true);
        } else if (back)
            Open(ENLPage::Pause);
        return;
    }
    const bool stow = press(EKeys::F4) && !hold(EKeys::LeftAlt) && !hold(EKeys::RightAlt);
    if ((Page == ENLPage::Play || Page == ENLPage::Phone) && press(EKeys::F3)) {
        Act(nl::ui::Bag);
        return;
    }
    if (Page == ENLPage::Play && (stow || press(EKeys::F7) || press(EKeys::F8))) {
        if (nl::BagSession::quickAction(stow ? 927 : press(EKeys::F7) ? 928 : 929, Bag)) {
            const FString name = UTF8_TO_TCHAR(nl::CampusBag::card(Bag.item()).name);
            Note(!Bag.showing() ? TEXT("已收起  ·  ") + name
                 : !BagVisibleAllowed()
                     ? name + TEXT("  ·  恢复步行后显示")
                     : name + FString(Bag.mode() == 1 ? TEXT("  ·  手持") : TEXT("  ·  背负")),
                 1.7);
            if (!bSandbox && !Save(false))
                Note(TEXT("穿戴已生效。写入旅程失败，请按 F6 重试。"), 4.0);
        } else
            Note(TEXT("按 F3 打开随身物品，选择一件穿戴。"), 2.4);
        return;
    }
#include "BusKeys.inl"
    if (bSandbox && bGameStarted && Page != ENLPage::Photo && Page != ENLPage::Bag &&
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
        if (Page == ENLPage::Story) {
            if (back || press(EKeys::B))
                StoryAction(nl::ui::CloseLetters);
            else if (confirm || press(EKeys::F) || press(EKeys::SpaceBar))
                StoryAction(nl::ui::ConfirmLetter);
            else if (press(EKeys::R))
                StoryAction(nl::ui::ReplayEnding);
            else if (press(EKeys::P))
                StoryAction(nl::ui::SaveIssue);
            else if (press(EKeys::T))
                StoryAction(nl::ui::ChangeFieldSite);
            else if (press(EKeys::I) && !InFinale())
                StoryAction(nl::ui::RereadLetters);
            else if (prev || up || scroll > 0)
                StoryAction(nl::ui::PreviousLetter);
            else if (next || down || scroll < 0)
                StoryAction(nl::ui::NextLetter);
            else if (press(EKeys::One))
                StoryAction(nl::ui::FirstStoryChoice);
            else if (press(EKeys::Two))
                StoryAction(1711);
            else if (press(EKeys::Three))
                StoryAction(1712);
            return;
        }
        if ((Page == ENLPage::Phone || Page == ENLPage::Map) && StoryLive() && press(EKeys::B)) {
            StoryAction(nl::ui::Letters);
            return;
        }
        if (Page == ENLPage::Repairs) {
            if (back)
                Act(nl::ui::CloseRepairs);
            else if (confirm || press(EKeys::End))
                Act(nl::ui::RepairAll);
            else if (prev || up || scroll > 0)
                Act(nl::ui::PreviousRepair);
            else if (next || down || scroll < 0)
                Act(nl::ui::NextRepair);
            else if (press(EKeys::M))
                Act(nl::ui::LocateRepair);
            else if (press(EKeys::K))
                Act(nl::ui::ShowObstruction);
            else if (press(EKeys::F5))
                Sandbox();
            return;
        }
#include "PostureMenuKeys.inl"
#include "ContactKeys.inl"
        if (Page == ENLPage::Observation && press(EKeys::F5)) {
            Sandbox();
            return;
        }
#include "FieldKeys.inl"
        if (Page == ENLPage::Bag) {
            if (press(EKeys::F3) || back) {
                Act(back ? 921 : 922);
                return;
            }
            if (confirm) {
                Act(926);
                return;
            }
            if (prev || next || scroll) {
                Act(prev || scroll > 0 ? 923 : 924);
                return;
            }
            if (up || down) {
                Act(up ? 933 : 934);
                return;
            }
            if (press(EKeys::Tab)) {
                Act(925);
                return;
            }
            if (stow || press(EKeys::F7) || press(EKeys::F8)) {
                Act(stow ? 927 : press(EKeys::F7) ? 928 : 929);
                return;
            }
            const FKey digits[] = {EKeys::One,  EKeys::Two, EKeys::Three, EKeys::Four,
                                   EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight};
            for (int i = 0; i < (BagUI.assigning() ? 3 : 8); ++i)
                if (press(digits[i])) {
                    Act((BagUI.assigning() ? 918 : 901) + i);
                    return;
                }
            return;
        }
        if (Page == ENLPage::Lesson) {
            const int option = press(EKeys::One) || press(EKeys::NumPadOne)       ? 1
                               : press(EKeys::Two) || press(EKeys::NumPadTwo)     ? 2
                               : press(EKeys::Three) || press(EKeys::NumPadThree) ? 3
                                                                                  : 0;
            if (back || press(EKeys::O))
                LessonAction(709);
            else if (confirm)
                LessonAction(WeatherClass.view() == nl::LessonView::Summary ? 710 : 704);
            else if (press(EKeys::R))
                LessonAction(708);
            else if (School.elective() && (prev || next || scroll != 0))
                LessonAction(prev || scroll < 0 ? 711 : 712);
            else if (School.elective() && press(EKeys::SpaceBar))
                LessonAction(713);
            else if (option > 0)
                LessonAction((WeatherClass.view() == nl::LessonView::Question ? 700 : 704) + option);
            return;
        }
        if (Page == ENLPage::Journal) {
            if (back || press(EKeys::I))
                JournalAction(nl::ui::CloseJournal);
            else if (confirm)
                JournalAction(nl::ui::TrackJournal);
            else if (press(EKeys::G))
                JournalAction(nl::ui::JournalPhoto);
            else if (prev || next || up || down || scroll != 0) {
                const int amount = prev || next ? ((JournalIndex & 1) ? -1 : 1) : up ? -2 : down ? 2 : -scroll;
                JournalAction(nl::ui::FirstStamp +
                              (JournalIndex + amount + nl::CampusJournal::count) % nl::CampusJournal::count);
            }
            return;
        }
        if (Page == ENLPage::Directory) {
            if (School.social()) {
                if (back || confirm || press(EKeys::Y))
                    Open(ENLPage::Play);
                else if (press(EKeys::R))
                    LeaveSchool();
                else if (StoryLive() && press(EKeys::B))
                    StoryAction(nl::ui::Letters);
                return;
            }
            if (School.library() && School.card.panel != nl::library::Panel::Plan) {
                auto& card = School.card;
                if (back || press(EKeys::G)) {
                    SchoolAction(nl::ui::CloseReader);
                    return;
                }
                if (press(EKeys::Y)) {
                    SchoolAction(nl::ui::LibraryGuide);
                    return;
                }
                if (press(EKeys::F5)) {
                    Sandbox();
                    return;
                }
                if (press(EKeys::F6)) {
                    Save(true);
                    return;
                }
                if (press(EKeys::R)) {
                    LeaveSchool();
                    return;
                }
                if (card.panel == nl::library::Panel::Reader) {
                    if (press(EKeys::F) || press(EKeys::C))
                        SchoolAction(nl::ui::LibraryCatalogue);
                    else if (prev || up || scroll > 0)
                        SchoolAction(nl::ui::PreviousPage);
                    else if (next || down || scroll < 0 || confirm)
                        SchoolAction(nl::ui::NextPage);
                } else if (confirm || press(EKeys::F)) {
                    SchoolAction(nl::ui::FirstBook + card.cursor);
                } else if (up || down || prev || next || scroll != 0) {
                    card.moveCursor(prev || next ? ((card.cursor & 1) ? -1 : 1) : up ? -2 : down ? 2 : -scroll);
                }
                return;
            }
            if (School.library() && press(EKeys::G)) {
                SchoolAction(nl::ui::LibraryCatalogue);
                return;
            }
            if (back || press(EKeys::Y)) {
                Open(ENLPage::Play);
                return;
            }
            if (press(EKeys::F5)) {
                Sandbox();
                return;
            }
            const FKey digits[] = {EKeys::One, EKeys::Two,   EKeys::Three, EKeys::Four, EKeys::Five,
                                   EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine};
            for (int i = 0; i < 9; ++i)
                if (press(digits[i])) {
                    if (School.active()) {
                        const int level = i + 1 - int(School.building().displayLevel(0));
                        if (level >= 0 && level < School.building().levels)
                            SchoolAction(nl::ui::FirstFloor + level);
                    } else if (i < nl::directory::count)
                        SchoolAction((bSandbox ? nl::ui::FirstBuilding : nl::ui::FirstEntrance) + i);
                    return;
                }
            if (School.active() && press(EKeys::R)) {
                LeaveSchool();
                return;
            }
            if (confirm && Hover >= 0)
                Act(Hover);
        } else if (Page == ENLPage::Roam) {
            if (press(EKeys::P) || (back && bFramePicker))
                FreeAction(nl::ui::Viewfinder);
            else if (back || confirm)
                Open(ENLPage::Play);
            else if (press(EKeys::F5))
                Sandbox();
            else if (bFramePicker) {
                if (prev || next || press(EKeys::Tab) || scroll) {
                    const int delta = (prev || scroll > 0) ? -1 : 1;
                    FreeAction(nl::frames::tab + (FramePage + delta + nl::frames::pages) % nl::frames::pages);
                    return;
                }
                const FKey keys[] = {EKeys::One,  EKeys::Two,  EKeys::Three,  EKeys::Four,
                                     EKeys::Five, EKeys::Six,  EKeys::Seven,  EKeys::Eight,
                                     EKeys::Nine, EKeys::Zero, EKeys::Hyphen, EKeys::Equals};
                static_assert(UE_ARRAY_COUNT(keys) == nl::frames::perPage);
                for (int j = 0; j < nl::frames::perPage; ++j)
                    if (press(keys[j])) {
                        FreeAction(nl::frames::first + nl::frames::slot(FramePage, j));
                        return;
                    }
            } else if (press(EKeys::Y))
                SchoolAction(nl::ui::Directory);
            else if (press(EKeys::K))
                BikeAction(nl::ui::Bikes);
            else if (press(EKeys::M))
                Open(ENLPage::Map);
            else if (press(EKeys::Z))
                ToggleFlight();
            else if (press(EKeys::T))
                Act(shiftHeld ? nl::ui::TwoHoursEarlier : nl::ui::TwoHoursLater);
            else if (press(EKeys::Zero))
                Act(nl::ui::PauseClock);
            else if (press(EKeys::B))
                Act(nl::ui::NextWeather);
            else if (press(EKeys::One))
                NewCar(0);
            else if (press(EKeys::Two))
                NewCar(1);
            else if (press(EKeys::Three))
                NewCar(2);
            else if (press(EKeys::Five))
                NewCar(3);
            else if (press(EKeys::Four))
                FreeAction(nl::ui::RideMetro);
            else if (press(EKeys::H))
                FreeAction(nl::ui::Basketball);
            else if (press(EKeys::U))
                FreeAction(nl::ui::Sparring);
        } else if (Page == ENLPage::Home) {
            if (press(EKeys::F5)) {
                Act(nl::ui::StartRoaming);
                return;
            }
            TArray<int> Options{nl::ui::NewProfile};
            if (bHasSave)
                Options.Insert(nl::ui::ContinueJourney, 0);
            Options.Append({nl::ui::StartRoaming, nl::ui::Handbook, nl::ui::QuitGame});
            int i = Options.IndexOfByKey(PageChoice);
            if (down || next)
                PageChoice = Options[(i + 1) % Options.Num()];
            if (up || prev)
                PageChoice = Options[(i + Options.Num() - 1) % Options.Num()];
            if ((Cursor - LastCursor).SizeSquared() > 3 && Options.Contains(Hover))
                PageChoice = Hover;
            if (confirm || press(EKeys::SpaceBar))
                Act(PageChoice);
        } else if (Page == ENLPage::Profile) {
            if (bConfirmJourney) {
                if (back) {
                    Act(nl::ui::CancelRestart);
                    return;
                }
                if (prev || next || up || down)
                    PageChoice =
                        PageChoice == nl::ui::CancelRestart ? nl::ui::ConfirmRestart : nl::ui::CancelRestart;
                if (confirm)
                    Act(PageChoice);
                return;
            }
            if (back) {
                Open(ENLPage::Home);
                return;
            }
            if (up)
                Section = (Section + 7) % 8;
            if (down)
                Section = (Section + 1) % 8;
            if (prev || next)
                Profile(Section, prev ? -1 : 1);
            if (press(EKeys::N)) {
                EditName(true);
                return;
            }
            if (confirm || press(EKeys::SpaceBar))
                Act(nl::ui::BeginJourney);
        } else if (Page == ENLPage::TransitCard) {
            if (press(EKeys::R)) {
                Act(nl::ui::TopUp);
                return;
            }
            if (press(EKeys::F) || confirm) {
                Act(nl::ui::TapFare);
                return;
            }
            if (back && Previous == ENLPage::Phone)
                Open(ENLPage::Phone);
            else if (back || press(EKeys::C) || press(EKeys::Tab))
                Open(ENLPage::Play);
        } else if (Page == ENLPage::Inspection) {
            if (back)
                Open(ENLPage::Play);
            else if (press(EKeys::X))
                Act(nl::ui::RushGate);
            else if (press(EKeys::G))
                Act(nl::ui::ParkByGate);
            else if (confirm || press(EKeys::E))
                Act(nl::ui::ConfirmInspection);
        } else if (Page == ENLPage::Bikes || Page == ENLPage::Scan) {
            if (press(EKeys::K) || press(EKeys::Tab)) {
                ScanEnd = 0;
                Open(ENLPage::Play);
                return;
            }
            if (back) {
                if (Page == ENLPage::Scan)
                    BikeAction(nl::ui::BackToBikes);
                else
                    Open(ENLPage::Play);
                return;
            }
            if (press(EKeys::M)) {
                Open(ENLPage::Map);
                return;
            }
            if (Page == ENLPage::Bikes) {
                if (prev || next)
                    BikeSelect = 1 - BikeSelect;
                if (press(EKeys::X) && bSandbox) {
                    Act(nl::ui::GateChallenge);
                    return;
                }
                if (press(EKeys::R) && (bSandbox || Bikes.onQuest()) && BikeSelect == 0) {
                    BikeAction(nl::ui::ToggleRecovery);
                    return;
                }
                if (confirm || press(EKeys::F)) {
                    const auto id = BikeSelect ? SharedChoice() : nl::BikeFleet::own;
                    BikeAction(Sim->driving >= 0 && (!bSandbox || Sim->driving == id) ? nl::ui::Dismount
                                                                                      : nl::ui::RideBike);
                }
                if (press(EKeys::G))
                    BikeAction(nl::ui::LocateBike);
            } else if (confirm) {
                if (ScanEnd > 0)
                    return;
                if (Bikes.rented(ScanId) || (Bikes.scanned == ScanId && Bikes.charge(ScanId) <= 0))
                    BikeAction(nl::ui::AnotherBike);
                else
                    BikeAction(Bikes.scanned == ScanId ? nl::ui::UnlockBike : nl::ui::ScanBike);
            }
        } else if (Page == ENLPage::Album) {
            if (back || press(EKeys::Tab)) {
                Act(nl::ui::CloseAlbum);
                return;
            }
            if (next || down || scroll < 0)
                Act(nl::ui::NextPhoto);
            if (prev || up || scroll > 0)
                Act(nl::ui::PreviousPhoto);
        } else if (Page == ENLPage::Pause) {
            if (prev || press(EKeys::Hyphen) || press(EKeys::Subtract)) {
                Act(nl::ui::LookSlower, shiftHeld);
                return;
            }
            if (next || press(EKeys::Equals) || press(EKeys::Add)) {
                Act(nl::ui::LookFaster, shiftHeld);
                return;
            }
            if (press(EKeys::End)) {
                Act(nl::ui::Repairs);
                return;
            }
            if (press(EKeys::Home)) {
                AdjustLook(0);
                return;
            }
            if (back || press(EKeys::P) || confirm)
                Open(ENLPage::Play);
            if (press(EKeys::M))
                Open(ENLPage::Map);
            if (press(EKeys::F5))
                Sandbox();
        } else if (Page == ENLPage::Phone) {
            if (press(EKeys::N)) {
                ContactAction(nl::ui::Contacts);
                return;
            }
            if (press(EKeys::O)) {
                ObserveAction(nl::ui::Observation);
                return;
            }
            if (press(EKeys::Period) || press(EKeys::MiddleMouseButton)) {
                PostureAction(nl::ui::Postures);
                return;
            }
            if (press(EKeys::I)) {
                JournalAction(nl::ui::Journal);
                return;
            }
            if (press(EKeys::F6)) {
                Act(nl::ui::SaveJourney);
                return;
            }
            if (press(EKeys::C)) {
                Act(nl::ui::TransitCard);
                return;
            }
            if (press(EKeys::K)) {
                BikeAction(nl::ui::Bikes);
                return;
            }
            if (press(EKeys::P)) {
                Act(nl::ui::Camera);
                return;
            }
            if (bSandbox && press(EKeys::Zero))
                Act(nl::ui::PauseClock);
            if (back || press(EKeys::Tab))
                Open(ENLPage::Play);
            if (press(EKeys::M))
                Open(ENLPage::Map);
            if (press(EKeys::G))
                Open(ENLPage::Album);
            if (press(EKeys::F5))
                Sandbox();
            if (bSandbox && press(EKeys::T))
                Act(shiftHeld ? nl::ui::TwoHoursEarlier : nl::ui::TwoHoursLater);
            if (bSandbox && press(EKeys::B))
                Act(nl::ui::NextWeather);
        } else if (Page == ENLPage::Map) {
            if (back || press(EKeys::M)) {
                Open(ENLPage::Play);
                return;
            }
            if (press(EKeys::RightMouseButton))
                ClearPin();
            if (scroll || press(EKeys::Equals) || press(EKeys::Hyphen))
                MapSize = nl::clamp(MapSize * ((scroll > 0 || press(EKeys::Equals)) ? 0.78 : 1.28), 225, 4050);
            MapCenter += nl::V{axis(EKeys::D, EKeys::A), axis(EKeys::S, EKeys::W)} * (Dt * MapSize * 0.54);
            MapCenter.x = nl::clamp(MapCenter.x, -3300, 100);
            MapCenter.z = nl::clamp(MapCenter.z, -1090, 1720);
            if (press(EKeys::SpaceBar)) {
                MapCenter = bRide ? Train->car().p : Sim->focus().p;
                MapSize = 1750;
            }
            if (press(EKeys::F5))
                Sandbox();
            if (confirm && bSandbox)
                Act(nl::ui::TeleportToMarker);
        }
        return;
    }
    float dx = 0, dy = 0;
    Controller->GetInputMouseDelta(dx, dy);
    dx += float(axis(EKeys::Right, EKeys::Left) * Dt * 710);
    dy += float(axis(EKeys::Up, EKeys::Down) * Dt * 560);
    TurnView(dx, dy, Dt);
    if (Page == ENLPage::Photo) {
        if (back || press(EKeys::P) || press(EKeys::RightMouseButton)) {
            FinishPhoto(EPhotoFinish::Cancel);
            return;
        }
        if (press(EKeys::Y) && CanSkipPhoto()) {
            FinishPhoto(EPhotoFinish::SkipImage);
            return;
        }
        if (press(EKeys::C) && CanPhotoStreet()) {
            TogglePhotoStreet();
            return;
        }
        if (press(EKeys::V) && CanPortrait()) {
            BeginPortrait(!bPortrait);
            return;
        }
        if (CanFrameFriends()) {
            const FKey frameKeys[] = {EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four};
            const FKey framePad[] = {EKeys::NumPadZero, EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree,
                                     EKeys::NumPadFour};
            for (int i = 0; i < 5; ++i)
                if (press(frameKeys[i]) || press(framePad[i])) {
                    SelectCompany(i);
                    return;
                }
            if (press(EKeys::G) && PortraitFriends.choice) {
                PortraitFriends.animation = (PortraitFriends.animation + 1) % 4;
                PortraitHint.Reset();
                return;
            }
        }
        if (scroll)
            PhotoFov = nl::clamp(PhotoFov - scroll * 5.0, 20.0, 95.0);
        if (confirm || click || press(EKeys::SpaceBar))
            Capture();
        return;
    }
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
#include "PosturePlayKeys.inl"
    if (press(EKeys::O) && !Sports.active() && !School.active() && !bRide && !Line.state.aboard &&
        !Flight.flying && !Court.active() && !Track.active() && !Action.drill.active()) {
        ObserveAction(nl::ui::Observation);
        return;
    }
    if (press(EKeys::N) && !Sports.active() && !Court.active() && !Track.active() && !Action.drill.active() &&
        !bRide && !Line.state.aboard && !Flight.flying && !School.active()) {
        ContactMeet();
        return;
    }
    if (press(EKeys::K)) {
        BikeAction(nl::ui::Bikes);
        return;
    }
    if (press(EKeys::C)) {
        Act(nl::ui::TransitCard);
        return;
    }
    if (press(EKeys::J) && StationPath >= 0 && !bRide && Sim->driving < 0) {
        bAutoExit = !bAutoExit;
        AutoLastIndex = -1;
        AutoProgress = 0;
        Note(bAutoExit ? TEXT("自动出站已开启。WASD 随时接手。") : TEXT("已停止自动出站。"), 2.45);
        return;
    }
    if (press(EKeys::F6)) {
        Save(true);
        return;
    }
    if (press(EKeys::End)) {
        RepairSite();
        return;
    }
    if (press(EKeys::F9)) {
        if (!bSandbox)
            Resume();
        return;
    }
    if (press(EKeys::F2)) {
        bHUD = !bHUD;
        return;
    }
    if (press(EKeys::P)) {
        Act(nl::ui::Camera);
        return;
    }
    if (Sports.active()) {
        if (press(EKeys::H)) {
            FieldAction(0);
            return;
        }
        if (press(EKeys::E) && Sports.soccer()) {
            FieldAction(1);
            return;
        }
        if (press(EKeys::R)) {
            FieldAction(2);
            return;
        }
        if (press(EKeys::V)) {
            bFirst = !bFirst;
            ViewPitch = bFirst ? -0.174 : -0.132;
            bViewSet = false;
        }
        Cmd.throttle = axis(EKeys::W, EKeys::S);
        Cmd.steer = axis(EKeys::D, EKeys::A);
        Cmd.sprint = shiftHeld;
        Cmd.view = ViewYaw;
        SportKeys = {click, hold(EKeys::LeftMouseButton), press(EKeys::RightMouseButton), Cmd.steer};
        Zoom = nl::clamp(Zoom - scroll * 0.09, 0.81, 1.36);
        return;
    }
    if (bSandbox) {
        if (press(EKeys::T))
            Act(shiftHeld ? nl::ui::TwoHoursEarlier : nl::ui::TwoHoursLater);
        if (press(EKeys::B))
            Act(nl::ui::NextWeather);
        if (press(EKeys::Zero))
            Act(nl::ui::PauseClock);
        if (press(EKeys::One)) {
            NewCar(0);
            return;
        }
        if (press(EKeys::Two)) {
            NewCar(1);
            return;
        }
        if (press(EKeys::Three)) {
            NewCar(2);
            return;
        }
        if (press(EKeys::Four)) {
            FreeAction(nl::ui::RideMetro);
            return;
        }
        if (press(EKeys::Five)) {
            NewCar(3);
            return;
        }
        if (press(EKeys::Z)) {
            ToggleFlight();
            return;
        }
    }
    if (Line.state.aboard)
        return;
    if (press(EKeys::V) && !Court.active()) {
        if (bRide)
            NextRailCamera();
        else {
            bFirst = !bFirst;
            ViewPitch = -0.079;
            bViewSet = false;
            ViewYaw = Sim->focus().ang;
        }
    }
    if (press(EKeys::H) && !bRide && !Flight.flying && Sim->driving < 0 && !School.active()) {
        if (Track.active()) {
            Track.cancel();
            return;
        }
        if (FieldAction(0))
            return;
        if (Sim->onFloor && !Bikes.toss.active() && Track.start(Sim->player)) {
            Scene.Sound(TEXT("stamp"), 0.48 * SoundVolume);
            ToastTime = 0.0;
            return;
        }
    }
    if (!bRide && !Flight.flying && Sim->driving < 0 && !School.active() &&
        (Court.active() || Action.drill.active() || nl::CourtPlay::available(Sim->player))) {
        if (press(EKeys::H)) {
            Action.stop();
            ToggleCourt();
            return;
        }
        if (press(EKeys::U) && bSandbox && nl::hall::floor(Sim->player)) {
            Court.stop();
            Practice();
            return;
        }
        if (Action.drill.over() && confirm) {
            Practice(true);
            return;
        }
    }
    if (Court.active()) {
        bCourtTap = click;
        bCourtHeld = hold(EKeys::LeftMouseButton);
        Cmd.throttle = axis(EKeys::W, EKeys::S);
        Cmd.steer = axis(EKeys::D, EKeys::A);
        Cmd.sprint = shiftHeld;
        Cmd.view = ViewYaw;
        return;
    }
    if (ActionsAllowed()) {
        Gesture = {click, hold(EKeys::LeftMouseButton), hold(EKeys::RightMouseButton), ViewYaw};
        if (click || Gesture.guard)
            bAutoExit = false;
        if (!bSandbox && click && !Action.marked)
            Note(TEXT("主线中需面向近处的人并长按左键。动手会受到处理。"), 2.7);
    }
    if (press(EKeys::Y)) {
        SchoolAction(nl::ui::Directory);
        return;
    }
    if (School.active()) {
        if (press(EKeys::R)) {
            LeaveSchool();
            return;
        }
        if (press(EKeys::F) || press(EKeys::E)) {
            Interact();
            return;
        }
        if (press(EKeys::G)) {
            SchoolAction(513);
            return;
        }
        if (press(EKeys::L)) {
            SchoolAction(514);
            return;
        }
        if (press(EKeys::O) && School.seat >= 0 && !School.library() && !School.social()) {
            LessonAction(nl::ui::FirstLessonAnswer);
            return;
        }
        if (School.seat >= 0 && (press(EKeys::A) || press(EKeys::D))) {
            SchoolAction(press(EKeys::A) ? 515 : 516);
            return;
        }
        if (press(EKeys::SpaceBar) && School.seat >= 0) {
            SchoolAction(512);
            return;
        }
        Cmd.jump = press(EKeys::SpaceBar);
        Cmd.jumpHeld = hold(EKeys::SpaceBar);
        Cmd.allowTraversal = true;
        Zoom = nl::clamp(Zoom - scroll * 0.12, 0.61, 2.3);
        Cmd.throttle = axis(EKeys::W, EKeys::S);
        Cmd.steer = axis(EKeys::D, EKeys::A);
        Cmd.sprint = shiftHeld;
        Cmd.view = ViewYaw;
        return;
    }
    if (!bRide && !Flight.flying) {
        if (press(EKeys::X) && Bikes.returning(*Sim) && (!bSandbox || shiftHeld)) {
            SlipGate();
            return;
        }
        if (press(EKeys::J) && Bikes.returning(*Sim)) {
            FenceRoute();
            return;
        }
        if (press(EKeys::G) && (Bikes.returning(*Sim) || Bikes.mayToss(*Sim))) {
            LiftBike(false);
            return;
        }
    }
    if (press(EKeys::X) && bSandbox && GuardHere() >= 0) {
        RushGate();
        return;
    }
    if (press(EKeys::E) && GuardHere() >= 0) {
        Inspect(false);
        return;
    }
    if (press(EKeys::F) || press(EKeys::E) || (bRide && confirm)) {
        Interact();
        return;
    }
    if (bRide) {
        if (press(EKeys::SpaceBar))
            Interact();
        if ((press(EKeys::G) || press(EKeys::R)) && Train->canExit()) {
            if (Train->target == 1)
                Board(1, -1);
            else if (Train->direction == 1) {
                Train->leave();
                Scene.Sound(TEXT("close"), 0.61 * SoundVolume);
            } else {
                Board(0, 1);
            }
        }
        return;
    }
    if (press(EKeys::R)) {
        if (Flight.flying) {
            ToggleFlight();
            return;
        }
        if (Sim->driving >= 0) {
            Sim->restoreVehicle();
            ViewYaw = Sim->focus().ang;
            bViewSet = false;
            Note(TEXT("载具已回到停放点。"));
        } else
            ResetOnFoot();
    }
    if (press(EKeys::L))
        bLights = !bLights;
    if (press(EKeys::H) && Sim->driving >= 0)
        Scene.Sound(TEXT("horn"), SoundVolume * 0.44);
    if (Flight.flying) {
        Flight.ascend = (hold(EKeys::SpaceBar) ? 1.0 : 0.0) -
                        (hold(EKeys::LeftControl) || hold(EKeys::RightControl) ? 1.0 : 0.0);
        Flight.speed = nl::clamp(Flight.speed * std::pow(1.25, scroll), 1.5, 70.0);
    } else
        Zoom = nl::clamp(Zoom - scroll * 0.12, 0.61, 2.3);
    Cmd.throttle = axis(EKeys::W, EKeys::S);
    Cmd.steer = axis(EKeys::D, EKeys::A);
    Cmd.sprint = shiftHeld;
    Cmd.jump = press(EKeys::SpaceBar);
    Cmd.brake = hold(EKeys::SpaceBar);
    Cmd.jumpHeld = Cmd.brake;
    Cmd.allowTraversal = true;
    Cmd.view = ViewYaw;
}

void ANingliuMode::Capture() {
    if ((Page != ENLPage::Photo && !ViewingIssue()) || bPhotoDelay)
        return;
    PhotoProblem.Reset();
    PhotoFile.Reset();
    if (FScreenshotRequest::IsScreenshotRequested()) {
        PhotoProblem = TEXT("相机正忙，请稍后重试。");
        return;
    }
    const FString Dir = PhotoDirectory();
    auto& files = IFileManager::Get();
    if (!files.DirectoryExists(*Dir) && !files.MakeDirectory(*Dir, true)) {
        PhotoProblem = TEXT("无法创建相册，请检查存储空间和文件夹写入权限。");
        return;
    }
    const FString stem = Dir / (TEXT("NUIST-") + FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S-%s")));
    const TCHAR* suffix = ViewingIssue()                         ? TEXT("-issue.png")
                          : bPausedStory                         ? TEXT("-group.png")
                          : Portrait() && PortraitFriends.choice ? TEXT("-friends.png")
                                                                 : TEXT(".png");
    PhotoFile = stem + suffix;
    if (files.FileExists(*PhotoFile))
        PhotoFile = stem + TEXT("-") + FGuid::NewGuid().ToString(EGuidFormats::Digits) + suffix;
    // Only publish a verified image under the album's NUIST-*.png pattern.
    PhotoPending = Dir / (TEXT("Pending-") + FGuid::NewGuid().ToString(EGuidFormats::Digits) + TEXT(".png"));
    bPhotoDelay = true;
    PhotoRequestTime = FPlatformTime::Seconds();
    FScreenshotRequest::RequestScreenshot(PhotoPending, false, false);
    Scene.Sound(TEXT("shutter"), SoundVolume * 0.75);
}

void ANingliuMode::FinishPhoto(EPhotoFinish How) {
    const bool skip = How == EPhotoFinish::SkipImage;
    if (skip && !CanSkipPhoto())
        return;
    if (How == EPhotoFinish::Poll && !bPhotoDelay)
        return;
    const bool proof = ViewingIssue() && PhotoFile.EndsWith(TEXT("-issue.png"));
    const bool cancel = How == EPhotoFinish::Cancel || (Page != ENLPage::Photo && !proof);
    const double elapsed = FPlatformTime::Seconds() - PhotoRequestTime;
    auto discardPending = [&]() {
        if (!PhotoPending.IsEmpty())
            IFileManager::Get().Delete(*PhotoPending, false, false, true);
        PhotoPending.Reset();
    };
    // The renderer shares this global request with other screenshot clients.
    // A stalled request must time out even when the game clock is paused.
    if (bPhotoDelay && FScreenshotRequest::IsScreenshotRequested() &&
        FScreenshotRequest::GetFilename() == PhotoPending) {
        if (!cancel && elapsed < 5.0)
            return;
        FScreenshotRequest::Reset();
        GAreScreenMessagesEnabled = GScreenMessagesRestoreState;
        if (!cancel) {
            discardPending();
            bPhotoDelay = false;
            PhotoProblem = TEXT("拍照超时，请重试。");
            return;
        }
    }
    if (cancel) {
        if (bPhotoDelay)
            Note(TEXT("已取消本次拍照。"));
        discardPending();
        bPhotoDelay = false;
        bPausedStory = false;
        PhotoProblem.Reset();
        PhotoFile.Reset();
        if (Page == ENLPage::Photo)
            Open(ENLPage::Play);
        return;
    }
    if (!skip) {
        // A full disk can leave a large but truncated file. Check the PNG
        // signature and final IEND chunk without loading the full screenshot.
        auto completePng = [&]() {
            if (PhotoPending.IsEmpty() || IFileManager::Get().FileSize(*PhotoPending) < 128)
                return false;
            TUniquePtr<FArchive> file(IFileManager::Get().CreateFileReader(*PhotoPending, FILEREAD_Silent));
            if (!file || file->TotalSize() < 128)
                return false;
            constexpr uint8 signature[] = {137, 80, 78, 71, 13, 10, 26, 10};
            constexpr uint8 endChunk[] = {0, 0, 0, 0, 73, 69, 78, 68, 174, 66, 96, 130};
            uint8 first[sizeof(signature)] = {}, last[sizeof(endChunk)] = {};
            file->Serialize(first, sizeof(first));
            file->Seek(file->TotalSize() - int64(sizeof(last)));
            file->Serialize(last, sizeof(last));
            return !file->IsError() && !FMemory::Memcmp(first, signature, sizeof(first)) &&
                   !FMemory::Memcmp(last, endChunk, sizeof(last));
        };
        if (!completePng()) {
            if (elapsed < 1.35)
                return;
            discardPending();
            bPhotoDelay = false;
            PhotoProblem = TEXT("照片未能完整写入，请检查存储空间和写入权限。");
            return;
        }
        if (!IFileManager::Get().Move(*PhotoFile, *PhotoPending, false, false, false, true)) {
            discardPending();
            bPhotoDelay = false;
            PhotoProblem = TEXT("无法保存到相册，请检查写入权限后重试。");
            return;
        }
        PhotoPending.Reset();
        PhotoCount = FMath::Min(PhotoCount + 1, 99999);
        UE_LOG(LogTemp, Display, TEXT("N219 PHOTO saved=%s group=%d"), *FPaths::GetCleanFilename(PhotoFile),
               bPausedStory ? 1 : 0);
    }
    if (proof) {
        bPhotoDelay = false;
        PhotoProblem.Reset();
        Note(TEXT("已存入相册  ·  Esc 收起小报，Tab 打开手机，G 查看"), 3.6);
        Save(false);
        return;
    }
    const bool group = bPausedStory && CanMeetFriends();
    const bool firstGroup = group && QuestStep < 3;
    bPhotoDelay = false;
    bPausedStory = false;
    PhotoProblem.Reset();
    Open(ENLPage::Play);
    if (!group) {
        Note(TEXT("照片已保存  ·  Tab 打开手机，G 查看相册"), 3.4);
        return;
    }
    // Keep the first group shot unless this journey has no printable file.
    // An old album may contain other saves' group photos. Never scan it to
    // guess a match. Only a successful new group photo can repair the link.
    if (!skip &&
        (firstGroup || IssuePhoto.IsEmpty() ||
         IFileManager::Get().FileSize(*(PhotoDirectory() / FPaths::GetCleanFilename(IssuePhoto))) < 128)) {
        IssuePhoto = FPaths::GetCleanFilename(PhotoFile);
        PrintPhoto = nullptr;
    }
    if (firstGroup) {
        QuestStep = 3;
        if (TrackedBike < 0 && Pin.IsSet && (Pin.Location - Sim->player.p).len() < 13.0) {
            Pin = {};
            RouteMode = -1;
        }
    }
    RecordVisit(nl::Footprint::GroupPhoto);
    UpdateMission();
    if (!Save(false)) {
        Note(skip ? TEXT("合影已完成，未保存照片。旅程存档失败，请按 F6 重试。")
                  : TEXT("合影照片已保存。旅程存档失败，请按 F6 重试。"),
             8.0);
    } else if (skip)
        Note(TEXT("合影已完成，未保存照片。按 P 可以重拍，按 B 查看室友来信。"), 7.0);
    else if (!firstGroup)
        Note(TEXT("室友合影已重拍  ·  Tab 打开手机，G 查看相册"), 4.0);
    else
        Note(TEXT("合影已保存   ·   小岑在沁园 22 栋等你，按 B 看室友来信。"), 7.0);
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
    const double gain = 0.00765 * (LookPercent * 0.01) * (Page == ENLPage::Photo ? 0.62 : 1.0);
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
