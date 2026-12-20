#include "NingliuMode.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"

namespace {
double WrapHour(double Minutes) {
    return std::fmod(Minutes + 1440.0, 1440.0);
}
}

void ANingliuMode::Act(int Code, bool FineLook) {
    // 帮助手册覆盖当前页面。关闭前，方向键和数字键只用于翻页。
    if (Code == nl::ui::Handbook || Page == ENLPage::Help)
        return ManualAction(Code);
    if (Code >= nl::desk::Open && Code < nl::desk::Last)
        return SemesterAction(Code);
    if (nl::busui::code(Code))
        return BusAction(Code);
    if (Code >= nl::ui::Letters && Code < 1720)
        return StoryAction(Code);
    if (Code >= nl::ui::Repairs && Code <= nl::ui::ShowObstruction)
        return RepairAction(Code);
    if (Code >= nl::ui::Contacts && Code <= nl::ui::NextTab)
        return ContactAction(Code);
    if (Code >= nl::ui::Observation && Code <= nl::ui::ObservationEnd)
        return ObserveAction(Code);
    if (Code >= nl::ui::Postures && Code <= nl::ui::PoseDown)
        return PostureAction(Code);
    if (Code >= nl::ui::Bag && Code < nl::ui::Postures)
        return BagAction(Code);
    if (Code >= nl::ui::Lesson && Code <= nl::ui::ResetSample)
        return LessonAction(Code);
    if (Code >= nl::ui::Journal && Code < 640)
        return JournalAction(Code);
    if (Code >= nl::ui::FirstBuilding && Code < nl::ui::Journal)
        return SchoolAction(Code);
    if (Code >= nl::ui::Roam && Code < nl::ui::FirstBuilding)
        return FreeAction(Code);
    if (nl::ui::isBike(Code))
        return BikeAction(Code);
    if (nl::ui::isLook(Code) && Page == ENLPage::Pause) {
        const int step = FineLook ? 5 : 25;
        AdjustLook(Code == nl::ui::LookSlower ? -step : Code == nl::ui::LookFaster ? step : 0);
        return;
    }
    if (Code >= nl::ui::ProfileNext && Code < nl::ui::ProfileNext + nl::ui::profileFields)
        return Profile(Code - nl::ui::ProfileNext, 1);
    if (Code >= nl::ui::ProfilePrevious && Code < nl::ui::ProfilePrevious + nl::ui::profileFields)
        return Profile(Code - nl::ui::ProfilePrevious, -1);
    if (Code >= nl::ui::FirstDestination && Code <= nl::ui::LastDestination)
        return Teleport(Code - nl::ui::FirstDestination);
    if (Code >= nl::ui::FirstShortcut && Code < nl::ui::FirstShortcut + nl::ui::shortcutCount) {
        ClearPin();
        return Teleport(Code - nl::ui::FirstShortcut);
    }
    MenuAction(Code);
}

void ANingliuMode::MenuAction(int Code) {
    switch (Code) {
        case nl::ui::MapCampus:
            if (bSportsMap) {
                MapCenter = CampusMapCenter;
                MapSize = CampusMapSize;
                bSportsMap = false;
            }
            break;
        case nl::ui::MapSports:
            if (!bSportsMap) {
                CampusMapCenter = MapCenter;
                CampusMapSize = MapSize;
            }
            BusUI.open = false;
            bSportsMap = true;
            MapCenter = {-2190.0, 429.0};
            MapSize = 2280.0;
            break;
        case nl::ui::NewProfile:
            Person = FNLStudent{};
            bGameStarted = false;
            Open(ENLPage::Profile);
            break;
        case nl::ui::ContinueJourney:
            if (!Resume())
                Note(TEXT("暂时没有可以读取的旅程。"));
            break;
        case nl::ui::QuitGame:
            if (!bTest) {
                if (!bSandbox && bGameStarted)
                    Save(false);
                UKismetSystemLibrary::QuitGame(this, PC(), EQuitPreference::Quit, false);
            }
            break;
        case nl::ui::ResumePlay:
            return Open(ENLPage::Play);
        case nl::ui::OpenMap:
            return Open(ENLPage::Map);
        case nl::ui::Phone:
            return Open(ENLPage::Phone);
        case nl::ui::SaveAndGoHome:
            if (!bSandbox && bGameStarted)
                Save(false);
            bGameStarted = false;
            bSandbox = false;
            Open(ENLPage::Home);
            break;
        case nl::ui::BeginJourney:
            return BeginJourney(false);
        case nl::ui::CancelRestart:
            if (bConfirmJourney) {
                bConfirmJourney = false;
                ConfirmMessage.Reset();
                Clicks.Reset();
            }
            break;
        case nl::ui::ConfirmRestart:
            if (bConfirmJourney)
                BeginJourney(true);
            break;
        case nl::ui::Title:
            return Open(ENLPage::Home);
        case nl::ui::Camera:
            PhotoProblem.Reset();
            bPausedStory = CanMeetFriends();
            PhotoFov = bPausedStory ? 61 : 62;
            Open(ENLPage::Photo);
            BeginPortrait(Sim->posture.active());
            break;
        case nl::ui::SaveJourney:
            Save(true);
            break;
        case nl::ui::ToggleSandbox:
            return Sandbox();
        case nl::ui::NextWeather:
            if (!bSandbox) {
                Sandbox();
                if (!bSandbox)
                    return;
            }
            WeatherMode = (WeatherMode + 1) % 4;
            Scene.Sound(TEXT("message"), 0.085 * SoundVolume);
            break;
        case nl::ui::TwoHoursLater:
            if (bSandbox)
                Sim->skytime = WrapHour(Sim->skytime + 120);
            break;
        case nl::ui::TwoHoursEarlier:
            if (bSandbox)
                Sim->skytime = WrapHour(Sim->skytime - 120);
            break;
        case nl::ui::NextQuality:
            Quality = (Quality + 1) % 3;
            Scene.Quality(Quality);
            break;
        case nl::ui::NextVolume:
            SoundVolume += 0.25;
            if (SoundVolume > 1.01)
                SoundVolume = 0;
            Scene.Sound(TEXT("message"), 0.52 * SoundVolume);
            break;
        case nl::ui::ToggleMusic:
            bMusic = !bMusic;
            break;
        case nl::ui::ToggleFullscreen:
            return ToggleScreen();
        case nl::ui::Album:
            return Open(ENLPage::Album);
        case nl::ui::PreviousPhoto:
            return SelectPhoto(AlbumIndex - 1);
        case nl::ui::NextPhoto:
            return SelectPhoto(AlbumIndex + 1);
        case nl::ui::CloseAlbum:
            if (Page == ENLPage::Album) {
                if (bJournalAlbum)
                    JournalAction(nl::ui::Journal);
                else
                    Open(ENLPage::Phone);
            } else
                Open(ENLPage::Play);
            break;
        case nl::ui::ClearMarker:
            ClearPin();
            Note(TEXT("已清除目的地。"));
            break;
        case nl::ui::TeleportToMarker:
            return WarpToPin();
        case nl::ui::MarkAtCursor:
            return PinMapCursor();
        case nl::ui::CloseMap:
            return Open(ENLPage::Play);
        case nl::ui::ToggleGuide:
            bGuide = !bGuide;
            break;
        case nl::ui::PauseClock:
            if (bSandbox)
                Sim->clockRate = Sim->clockRate > 0 ? 0 : 0.1;
            break;
        case nl::ui::LeaveSandbox:
            if (bSandbox)
                Sandbox();
            break;
        case nl::ui::StartRoaming:
            return StartFreeRoam();
        case nl::ui::LeaveTrain:
            Open(ENLPage::Play);
            if (bRide)
                Interact();
            break;
        case nl::ui::SpawnCar:
            if (bSandbox)
                NewCar(0);
            break;
        case nl::ui::SpawnBus:
            if (bSandbox)
                NewCar(1);
            break;
        case nl::ui::SpawnBike:
            if (bSandbox)
                NewCar(2);
            break;
        case nl::ui::ToggleHUD:
            bHUD = !bHUD;
            break;
        case nl::ui::Pause:
            return Open(ENLPage::Pause);
        case nl::ui::ConfirmInspection:
            return Inspect(true);
        case nl::ui::RushGate:
            return RushGate();
        case nl::ui::GateChallenge:
            return GateChallenge();
        case nl::ui::ParkByGate:
            return ParkByGate();
        case nl::ui::TransitCard:
            ToastTime = 0;
            Open(ENLPage::TransitCard);
            break;
        case nl::ui::TopUp:
            if (Page == ENLPage::TransitCard)
                TopUpCard();
            break;
        case nl::ui::TapFare:
            if (Page == ENLPage::TransitCard && !bRide && Sim->driving < 0 && City.gateAt(Sim->player) >= 0) {
                Open(ENLPage::Play);
                TapFare();
            }
            break;
        default:
            break;
    }
}

void ANingliuMode::BagAction(int Code) {
    if (Code == nl::ui::Bag && bGameStarted) {
        ToastTime = 0.0;
        BagUI.open(Bag);
        Open(ENLPage::Bag);
        return;
    }
    if (Page != ENLPage::Bag || Code == nl::ui::Bag)
        return;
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
}

void ANingliuMode::TopUpCard() {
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
}

void ANingliuMode::StartFreeRoam() {
    // 从标题页直接进漫游，保留玩家上次的主线进度。
    bGameStarted = false;
    Start(true);
    StoryBackup.Empty();
    EnableFreedom();
    SendTo({-1171.4, 464.45}, -1.37);
    Note(TEXT("自由漫游  ·  Q 漫游面板    Z 自由飞行    M 传送    F5 返回旅程"), 6.2);
}

void ANingliuMode::WarpToPin() {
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

int ANingliuMode::EntranceAtCursor(double LabelDistance) const {
    int named = -1, nearest = -1;
    double gap = std::min(22.0, MapSize * 0.018);
    for (int i = 0; i < nl::planSites; ++i) {
        if (Pin.Label == SchoolName(i))
            named = i;
        const double d = (nl::teachingSite(i).outside().p - MapCursor).len();
        if (d < gap && (!nl::commons::valid(i) || d < 6.0)) {
            gap = d;
            nearest = i;
        }
    }
    // 直接点门口时，用门口坐标覆盖附近的楼名，避免传到相邻宿舍。
    const bool onDoor = nearest >= 0 && gap < 1.25 && gap < LabelDistance;
    return named < 0 || onDoor ? nearest : named;
}

void ANingliuMode::PinMapCursor() {
    if (TrackingRecovery() && CanPauseRecovery())
        TrackRecovery(false);
    ClearPin();
    const auto cursor = MapCursor;
    Pin = {cursor, TEXT("自选地点"), 0.05, true};
    double labelDistance = MapSize * 0.019;
    for (const auto& p : City.labels) {
        if (p.kind == "commons" && MapSize > 920.0)
            continue;
        const double d = (p.p - cursor).len();
        if (d < labelDistance) {
            labelDistance = d;
            Pin = {p.p, FString(UTF8_TO_TCHAR(p.name.c_str())),
                   p.kind == "tunnel" ? City.ground(p.p, -4.4).h : 0.05, true};
        }
    }
    const int dest = EntranceAtCursor(labelDistance);
    if (dest >= 0) {
        const auto at = nl::teachingSite(dest).outside();
        Pin = {at.p, SchoolName(dest), at.h, true};
    }
    if ((Pin.Location - nl::feng::origin).size2() < 135.0 * 135.0)
        Pin.Height = City.ground(Pin.Location).h;
    Note(FString(TEXT("目的地  ·  ")) + Pin.Label, 1.65);
}
