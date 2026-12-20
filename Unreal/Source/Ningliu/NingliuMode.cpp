#include "NingliuMode.h"
#include "CampusReadings.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "GameFramework/GameUserSettings.h"
#include "Camera/CameraActor.h"
#include "Engine/Texture2D.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SWeakWidget.h"
#include "Layout/Margin.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"
#include "CampusFont.h"

ANingliuMode::ANingliuMode() {
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    PrimaryActorTick.TickGroup = TG_PrePhysics;
    DefaultPawnClass = nullptr;
    HUDClass = ANingliuHUD::StaticClass();
    PlayerControllerClass = APlayerController::StaticClass();
    bStartPlayersAsSpectators = false;
}

APlayerController* ANingliuMode::PC() const {
    return GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
}

void ANingliuMode::BeginPlay() {
    Super::BeginPlay();
    bTest = FParse::Param(FCommandLine::Get(), TEXT("NingTest"));
    if (bTest) {
        bAudioCheck = FParse::Param(FCommandLine::Get(), TEXT("NingAudioCheck")) &&
                      FParse::Param(FCommandLine::Get(), TEXT("DeterministicAudio"));
        bFilm = FParse::Param(FCommandLine::Get(), TEXT("NingFilm"));
        bBreakFilm = bFilm && FParse::Param(FCommandLine::Get(), TEXT("NingBreakFilm")) &&
                     FParse::Param(FCommandLine::Get(), TEXT("DeterministicAudio"));
        bTrailer = bFilm && FParse::Param(FCommandLine::Get(), TEXT("NingTrailer")) &&
                   FParse::Param(FCommandLine::Get(), TEXT("DeterministicAudio"));
        bKitFilm = bFilm && FParse::Param(FCommandLine::Get(), TEXT("NingKitReel")) &&
                   FParse::Param(FCommandLine::Get(), TEXT("DeterministicAudio"));
        if (bFilm && FParse::Param(FCommandLine::Get(), TEXT("DeterministicAudio")))
            FParse::Value(FCommandLine::Get(), TEXT("NingTour="), TourReel);
        bFilmProof = FParse::Param(FCommandLine::Get(), TEXT("NingProof"));
        FString List;
        if (!FParse::Value(FCommandLine::Get(), TEXT("NingShots="), List, false))
            List = TEXT("title,student,cabin,doors,platform,exit,car,gate,weather,library,map,night");
        List.ParseIntoArray(TestShots, TEXT(","), true);
        TestDir = FPaths::ProjectSavedDir() / TEXT("Review");
        FParse::Value(FCommandLine::Get(), TEXT("NingDir="), TestDir);
        TestDir = FPaths::ConvertRelativePathToFull(TestDir);
        IFileManager::Get().MakeDirectory(*TestDir, true);
    }
    UE_LOG(LogTemp, Display, TEXT("N219 BEGIN %s"), *FPaths::ProjectContentDir());
    if (!Scene.Load(GetWorld(), City)) {
        Status = TEXT("校园数据读取失败。请确认游戏文件齐全。");
        UE_LOG(LogTemp, Error, TEXT("N219 campus asset load failed"));
        if (bTest)
            FPlatformMisc::RequestExit(false);
        return;
    }
    if (!bTest || bAudioCheck || bBreakFilm || bTrailer || bKitFilm || TourReel)
        Scene.PreloadCues();
    // A map pin and its travel destination should be the same point,
    // including raised landings and doors in a wing of a larger block.
    for (int i = 0; i < nl::planSites; ++i) {
        const auto& site = nl::teachingSite(i);
        const auto at = site.outside();
        const auto existing = std::find_if(City.labels.begin(), City.labels.end(),
                                           [&](const auto& p) { return p.name == site.name; });
        if (existing == City.labels.end())
            City.labels.push_back({site.name, at.p, at.ang, nl::commons::valid(i) ? "commons" : "building"});
        else {
            existing->p = at.p;
            existing->angle = at.ang;
        }
    }
    BreakView.Bind(*this);
    Sim = MakeUnique<nl::Run>(City);
    Bikes.init(*Sim);
    Train = MakeUnique<nl::S8>(City);
    Scene.BuildParking(*Sim);
    Lessons.Init(Scene);
    Life = MakeUnique<nl::CampusLife>(City);
    Navigator = MakeUnique<nl::Pathfinder>(City);
    if (Line.build(City, *Navigator))
        BusLook.Build(Scene, City, Line, Sim.Get());
    Scene.Sky();
    Scene.Quality(Quality);
    People[0] = Scene.Rig(TEXT("male"));
    People[1] = Scene.Rig(TEXT("female"));
    for (auto& Actor : People)
        Actor.Show(false);
    for (int j = 0; j < 3; j++) {
        Roommates[j] = Scene.Rig(j == 1 ? TEXT("female") : TEXT("male"));
        if (j == 0)
            Scene.Outfit(Roommates[j], 2, 2, 0, 3, true);
        if (j == 1)
            Scene.Outfit(Roommates[j], 3, 3, 1, 4, false);
        if (j == 2)
            Scene.Outfit(Roommates[j], 1, 0, 3, 1, false);
        Roommates[j].Color(TEXT("shoes"), FNLScene::Color(j == 0 ? 0xe1d5bb : j == 1 ? 0xf9efe0 : 0x333c48));
        Roommates[j].Pose({{-1528.48 + 1.02 * j, 253.6 - 0.18 * j}, 0.079, 0.28 + 0.15 * j});
    }
    for (const auto& Vehicle : Sim->cars) {
        Cars.Add(Scene.Rig(Vehicle.type == nl::Type::Shuttle   ? TEXT("bus")
                           : Vehicle.type == nl::Type::Scooter ? TEXT("bike")
                                                               : TEXT("car")));
        Cars.Last().Pose(Vehicle.pose);
        if (Vehicle.type == nl::Type::Scooter)
            Cars.Last().Color(TEXT("coat"),
                              FNLScene::Color(Cars.Num() - 1 == nl::BikeFleet::own ? 0xf07929 : 0x0aa7a8));
        if (Cars.Num() == 4)
            Cars.Last().Color(TEXT("coat"), FNLScene::Color(0xa34531));
        if (Cars.Num() == 6)
            Cars.Last().Color(TEXT("coat"), FNLScene::Color(0xe5e0d3));
    }
    for (int j = 0; j < 4; j++) {
        TrainCars.Add(Scene.Rig(TEXT("metro"), false));
        TrainCars.Last().Show(false);
    }
    ApplyLook();
    if (auto* P = PC()) {
        if (!P->GetHUD<ANingliuHUD>())
            P->ClientSetHUD(ANingliuHUD::StaticClass());
        if (auto* UI = P->GetHUD())
            UI->bShowHUD = true;
        UE_LOG(LogTemp, Display, TEXT("N219 Controller HUD=%s Input=%s"), *GetNameSafe(P->GetHUD()),
               *GetNameSafe(P->PlayerInput));
        P->bAutoManageActiveCameraTarget = false;
        P->SetViewTarget(Scene.Camera);
        if (P->PlayerCameraManager)
            P->PlayerCameraManager->ViewPitchMax = 89.95f;
    }
    bHasSave = HasSavedJourney();
    ReadLookSetting();
    bReady = true;
    if (bTest && FParse::Param(FCommandLine::Get(), TEXT("NingVerify")))
        ValidateGameplay();
    Open(ENLPage::Home);
    UpdateVisuals(0.016);
    UpdateCamera(0.016);
    if (!bTest && FParse::Param(FCommandLine::Get(), TEXT("Continue")))
        Resume();
    UE_LOG(LogTemp, Display, TEXT("N219 READY stations=%d vehicles=%d"), (int)City.stations.size(), Cars.Num());
}

void ANingliuMode::EndPlay(const EEndPlayReason::Type Reason) {
    if (bInputName)
        EditName(false);
    if (bReady && bGameStarted && !bSandbox && !bTest)
        Save(false);
    KitView.Silence();
    Scene.Clear();
    Navigator.Reset();
    Life.Reset();
    Train.Reset();
    Sim.Reset();
    Super::EndPlay(Reason);
}

void ANingliuMode::Open(ENLPage NewPage) {
    if (NewPage == ENLPage::Help) {
        ManualAction(nl::ui::Handbook);
        return;
    }
    if (bInputName)
        EditName(false);
    if (NewPage != ENLPage::Play) {
        Sports.pause();
        SportKeys = {};
        Court.cancel();
        bCourtTap = bCourtHeld = false;
        Gesture = {};
        Action.confirm = 0.0;
        Action.arming = false;
        Action.buffer = false;
    }
    if (NewPage != ENLPage::Lesson)
        WeatherClass.close();
    if (NewPage != ENLPage::Photo) {
        bPortrait = false;
        PortraitFriends.clear();
        PortraitHint.Reset();
    }
    Previous = Page;
    Page = NewPage;
    PhaseSeconds = 0;
    if (Page != ENLPage::Photo)
        bQuietPhoto = false;
    // A preset warps and opens the camera in the same update. Populate
    // once at the destination, without advancing the simulation clock.
    if (CanPhotoStreet() && Life->actors.empty())
        Life->tick(0.0, *Sim);
    if (Page != ENLPage::Album || Previous != ENLPage::Journal)
        bJournalAlbum = false;
    bConfirmJourney = false;
    ConfirmMessage.Reset();
    Hover = -1;
    Clicks.Reset();
    PageChoice = 0;
    bViewSet = false;
    if (Previous == ENLPage::Story && Page != ENLPage::Story)
        PhotoProblem.Reset();
    if (Page == ENLPage::Story)
        PrepareIssuePhoto();
    else if (Previous == ENLPage::Story)
        PrintPhoto = nullptr;
    if (Page == ENLPage::Album)
        RefreshAlbum();
    else if (Previous == ENLPage::Album || Previous == ENLPage::Journal) {
        PersonalPhoto = AerialPhoto = nullptr;
        AlbumFiles.Reset();
    }
    if (Page == ENLPage::Bikes)
        BikeSelect =
            Sim->driving >= 0 && Bikes.valid(Sim->driving) && Sim->driving != nl::BikeFleet::own ? 1 : 0;
    if (Page == ENLPage::Map) {
        bSportsMap = false;
        BusUI.open = false;
        MapCenter = Sim->focus().p;
        MapSize = 1850;
        if (bRide)
            MapCenter = Train->car().p;
    }
    if (Page == ENLPage::Profile) {
        Section = 0;
        ApplyLook();
    }
    if (Page == ENLPage::Home)
        PageChoice = bHasSave ? nl::ui::ContinueJourney : nl::ui::NewProfile;
    MenuPointer();
}

void ANingliuMode::MenuPointer() {
    bool Pointer = Page != ENLPage::Play && Page != ENLPage::Photo;
    if (auto* P = PC()) {
        if (!bTest) {
            P->bShowMouseCursor = Pointer;
            P->bEnableClickEvents = Pointer;
            P->bEnableMouseOverEvents = false;
            if (Pointer)
                P->SetInputMode(
                    FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(
                        EMouseLockMode::DoNotLock));
            else
                P->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
        }
    }
}

void ANingliuMode::ApplyLook() {
    for (int i = 0; i < 2; i++) {
        Scene.Outfit(People[i], Person.Jacket, Person.Pants, Person.Hair, Person.Bag, Person.Glasses);
    }
}

void ANingliuMode::Start(bool bSkip) {
    if (!Sim)
        return;
    if (bGameStarted && !bSandbox && Page != ENLPage::Profile)
        Save(false);
    if (!Damage.sites.empty())
        BreakView.Clear(*this);
    Damage.clear();
    Damage.allowFence = false;
    RepairIndex = 0;
    bBreakFraming = false;
    CaptureFov = 66.0;
    Scene.StopBreakSounds();
    Scene.StopFieldSounds();
    Foot.reset();
    Sim = MakeUnique<nl::Run>(City);
    Bikes.init(*Sim);
    Train = MakeUnique<nl::S8>(City);
    Life->reset();
    Roadside.clear();
    Bump.reset();
    Action.stop();
    Gesture = {};
    Record = {};
    Response.clear();
    Track = {};
    Sports = {};
    SportKeys = {};
    Court.stop();
    bCourtTap = bCourtHeld = false;
    Kit = {};
    Flight = {};
    bCarry = true;
    School = {};
    bElevator = bTightCamera = false;
    GuidedRoom = -1;
    OnRoute = 0;
    StationPath = -1;
    PassedGate = 0;
    QuestStep = 0;
    PhotoCount = 0;
    IssuePhoto.Reset();
    PrintPhoto = nullptr;
    Edition = {};
    StoryPanel = StoryCursor = HistoryPage = 0;
    Tray = -1;
    bStoryMistake = false;
    bAutoExit = false;
    AutoLastIndex = -1;
    RouteMode = -1;
    Route.clear();
    TrackedBike = ScanId = -1;
    ScanEnd = 0;
    bPausedStory = false;
    bPhotoDelay = false;
    Zoom = 1;
    MapSize = 1775;
    RouteLength = 0;
    Line.restore({});
    BusUI = {};
    Bag = {};
    BagUI.reset();
    BusRelief.reset();
    WeatherLessons.reset();
    WeatherClass.close();
    Semester = {};
    AcademicMinute = -1;
    Desk = {};
    DeskMessage.Reset();
    Contacts.reset();
    ResetContactUI();
    FieldBook.reset();
    FieldUI.reset();
    Journal.reset();
    JournalAlert = -1;
    JournalIndex = 0;
    JournalUntil = 0.0;
    Goal = {};
    ClearPin();
    bReturnLater = false;
    StoryBackup.Empty();
    Toast.Empty();
    PhotoFile.Empty();
    bRide = true;
    bGameStarted = true;
    bSandbox = false;
    bFast = false;
    bFirst = false;
    bHUD = true;
    bLights = false;
    bIntroAnnounced = false;
    ViewIdle = 0;
    ViewYaw = 0.25;
    ViewPitch = -0.156;
    RailPan = 0;
    RailPitch = 0.044;
    Weather = 0;
    TargetWeather = 0;
    WeatherMode = 0;
    LastSave = Seconds;
    WorldTime = 0;
    RailStartWorld = 0.0;
    bRailManual = bSkip;
    CameraStyle = 0;
    Sim->metro.board();
    Train->begin(bSkip);
    ApplyLook();
    Open(ENLPage::Play);
    Scene.SyncRail(false, false);
    Train->announcement = 0;
    AnnouncementTime = bSkip ? Scene.Sound(TEXT("arrive"), 0.77 * SoundVolume, 1.0, Train->arrivalLead() - 0.05)
                             : Scene.Sound(TEXT("next"), 0.8 * SoundVolume);
}

void ANingliuMode::Note(FString Text, double Duration) {
    Toast = MoveTemp(Text);
    ToastTime = Duration;
}

void ANingliuMode::Profile(int Row, int Delta) {
    auto flip = [&](int& Value, int Count) {
        Value = (Value + Count + Delta) % Count;
    };
    Section = Row;
    switch (Row) {
        case 0:
            EditName(true);
            return;
        case 1:
            flip(Person.Gender, 2);
            break;
        case 2:
            flip(Person.Jacket, 8);
            break;
        case 3:
            flip(Person.Pants, 4);
            break;
        case 4:
            flip(Person.Hair, 4);
            break;
        case 5:
            flip(Person.Bag, 6);
            break;
        case 6:
            Person.Glasses = !Person.Glasses;
            break;
        case 7:
            flip(Person.College, 10);
            break;
        default:
            break;
    }
    ApplyLook();
    Scene.Sound(TEXT("step_alt"), 0.065 * SoundVolume, 1.66);
}

void ANingliuMode::EditName(bool Begin) {
    if (!GEngine || !GEngine->GameViewport || bTest)
        return;
    if (Begin && !bInputName) {
        TextEntry = SNew(SEditableTextBox)
                        .Text(FText::FromString(Person.Name))
                        .Font(CampusFont(24))
                        .SelectAllTextWhenFocused(true)
                        .OnTextCommitted_Lambda([this](const FText& NewText, ETextCommit::Type How) {
                            if (!bInputName)
                                return;
                            FString S = NewText.ToString().TrimStartAndEnd().Left(12);
                            if (!S.IsEmpty() && How != ETextCommit::OnCleared)
                                Person.Name = S;
                            EditName(false);
                            KeyDelay = 0.27;
                        });
        NameOverlay =
            SNew(SBorder)
                .HAlign(HAlign_Center)
                .VAlign(VAlign_Center)
                .BorderBackgroundColor(FLinearColor(
                    0.012f, 0.021f, 0.035f,
                    0.82f))[SNew(SBox).WidthOverride(435).HeightOverride(76)[TextEntry.ToSharedRef()]];
        bInputName = true;
        GEngine->GameViewport->AddViewportWidgetContent(NameOverlay.ToSharedRef(), 300);
        FSlateApplication::Get().SetKeyboardFocus(TextEntry, EFocusCause::SetDirectly);
    } else if (!Begin) {
        bInputName = false;
        if (NameOverlay.IsValid())
            GEngine->GameViewport->RemoveViewportWidgetContent(NameOverlay.ToSharedRef());
        NameOverlay.Reset();
        TextEntry.Reset();
        FSlateApplication::Get().SetAllUserFocusToGameViewport(EFocusCause::SetDirectly);
    }
}

void ANingliuMode::Board(int Target, int Direction) {
    CancelBus();
    if (bSandbox && !Sim->metro.inside())
        Sim->metro.board(Target);
    if (!Sim->metro.inside()) {
        Note(TEXT("请先在站厅刷码进站。"));
        return;
    }
    if (!LeavePosture())
        return;
    Sim->metro.board(Sim->metro.origin);
    ParkDriving();
    bAutoExit = false;
    StationPath = -1;
    TrackedBike = -1;
    bRide = true;
    Train->begin(true, Target, Direction);
    RailPan = 0;
    RailPitch = 0.037;
    CameraStyle = 0;
    Train->tick(0.1, true);
    Train->tick(1.7, true);
    Train->leave();
    bViewSet = false;
    ClearPin();
    RailStartWorld = WorldTime;
    bRailManual = true;
    Scene.SyncRail(false, false);
    Train->announcement = 0;
    AnnouncementTime = 0.0;
    Scene.Sound(TEXT("close"), 0.57 * SoundVolume);
}

bool ANingliuMode::NearStory() const {
    return Sim && nl::V(Sim->focus().p - nl::V{-1527.39, 253.4}).len() < 12.7 && Sim->focus().h < 4;
}

bool ANingliuMode::IsAtStation() const {
    if (!Sim || bRide || Sim->driving >= 0 || Sim->player.h < 11.8 || !Sim->metro.inside())
        return false;
    for (const auto& Station : City.stations) {
        nl::V delta = Sim->player.p - Station.p;
        if (std::abs(delta.dot(nl::front(Station.angle))) < 43.5 &&
            std::abs(delta.dot(nl::right(Station.angle)) + 2.775) < 11.3)
            return true;
    }
    return false;
}

void ANingliuMode::Interact() {
    if (Line.state.aboard) {
        BusAction(nl::busui::action);
        return;
    }
    if (School.active()) {
        SchoolAction(nl::ui::InteractIndoors);
        return;
    }
    if (StoryLive() && Edition.beat == nl::story::Beat::Reunion && CanMeetFriends()) {
        StoryPrompt();
        return;
    }
    const int schoolId = SchoolDoor();
    if (schoolId >= 0) {
        EnterSchool(schoolId);
        return;
    }
    if (Flight.flying) {
        if (Sim->driving >= 0)
            FreeWarp(Sim->focus(), -1, true);
        else
            ToggleFlight();
        return;
    }
    if (bRide) {
        if (!Train->canExit()) {
            if (Train->phase == nl::S8::Approaching || Train->phase == nl::S8::Departing) {
                if (Train->phase == nl::S8::Departing) {
                    int d = Train->direction;
                    Train->begin(true, 1 - Train->target, d);
                } else
                    Train->time = Train->duration - 0.02;
                Scene.SyncRail(false, false);
                Train->announcement = 0;
                AnnouncementTime =
                    Scene.Sound(Train->target == 0 ? TEXT("arrive") : TEXT("xie"), 0.77 * SoundVolume, 1.0,
                                Train->arrivalLead() - (Train->duration - Train->time));
                if (CameraStyle != 0 || !bRailManual) {
                    RailPan = 0.0;
                    RailPitch = 0.04;
                }
                CameraStyle = 0;
                bRailManual = true;
                RailStartWorld = WorldTime - 25.0;
            }
            return;
        }
        bRide = false;
        StationPath = Train->pathIndex();
        OnRoute = 1;
        Sim->metro.shut();
        Sim->metro.site = Train->target;
        const auto& Path = City.paths[StationPath];
        if (Path.size() < 2)
            return;
        const auto& a = Path[0];
        ViewYaw = (Path[1].p - a.p).yaw();
        ViewPitch = -0.19;
        Sim->place(a.p, ViewYaw, a.h);
        bFirst = false;
        bViewSet = false;
        ViewIdle = 0;
        Life->reset();
        if (bSandbox)
            Note(TEXT("自由漫游  ·  J 自动出站    Z 起飞    Q 漫游面板"), 3.1);
        else if (Train->target == 0) {
            QuestStep = std::max(QuestStep, 1);
            Note(TEXT("信息工程大学站  ·  沿站台前往 2 号口"), 4.8);
        } else
            Note(TEXT("卸甲甸站  ·  过天桥去对面站台，可坐回信息工程大学站"), 6.8);
        Scene.Sound(TEXT("message"), 0.32 * SoundVolume);
        if (!bSandbox)
            Save(false);
        return;
    }
    bool was = Sim->driving >= 0;
    if (!was && TapFare())
        return;
    const int old = Sim->driving, nearId = was ? -1 : Bikes.interactionTarget(*Sim, TrackedBike);
    if (!was && CanMeetFriends() && (QuestStep < 3 || nearId < 0)) {
        Act(nl::ui::Camera);
        return;
    }
    if (!was && Bikes.valid(nearId)) {
        BikeResult(Bikes.interact(*Sim, nearId));
        return;
    }
    if (!was && nearId < 0 && !Sim->inWater && !IsAtStation()) {
        if (const auto* stop = nl::readings::nearPoint(Sim->player)) {
            Note(FString(UTF8_TO_TCHAR(stop->text)), 5.2);
            return;
        }
    }
    if (IsAtStation() && !was && nearId < 0) {
        double d0 = (City.stations[0].p - Sim->player.p).len();
        int site = d0 < 60 ? 0 : 1;
        const nl::Halt& s = City.stations[site];
        double u = (Sim->player.p - s.p).dot(nl::right(s.angle));
        if (!bSandbox && ((site == 1 && u > -5.55) || (site == 0 && u < 0))) {
            Note(site ? TEXT("回南信大的列车停在天桥另一侧，按 R 可直接换站台。")
                      : TEXT("去卸甲甸请到另一侧站台。"),
                 4.5);
            return;
        }
        Board(site, site ? -1 : 1);
        return;
    }
    if (Sim->interact(nearId)) {
        bViewSet = false;
        ViewIdle = 5;
        ViewPitch = -0.178;
        ViewYaw = Sim->focus().ang;
        Scene.Sound(was ? TEXT("latch") : TEXT("start"), 0.59 * SoundVolume);
        if (!was)
            Note(TEXT("W 加速   S 制动 / 倒车   空格 手刹   V 切换视角   F 下车"), 5.8);
        else if (Bikes.valid(old)) {
            if (Bikes.hasPermit(old))
                RecordVisit(nl::Footprint::SharedReturn);
            Bikes.departed(*Sim, old);
            BikeNotice();
            ResumeWalk();
            if (!bSandbox)
                Save(false);
        } else if (HasTransfer())
            ResumeWalk();
        else
            Note(TEXT("已停车  ·  F 可再次上车"), 2.0);
    } else if (bSandbox && was)
        FreeWarp(Sim->focus(), -1);
    else if (bSandbox)
        Note(TEXT("按 Q 选择地点和载具，按 Z 自由飞行。"));
    else if (was)
        Note(TEXT("先减速至 15 km/h 以下，并留出车门空间。"), 2.3);
    else
        Note(City.inCampusAt(Sim->player.p, Sim->player.h) ? TEXT("靠近轿车、校园小公交或电动车后按 F。")
                                                           : TEXT("校外可开轿车。电动车和小公交在校内使用。"),
             2.8);
}

void ANingliuMode::SendTo(nl::V p, double Heading, double H) {
    CancelBus();
    Sports.stop();
    SportKeys = {};
    if (Track.active())
        Track.tick({}, 0.0, false, true, true);
    Bump.reset();
    LeaveSchool(false);
    ParkDriving();
    StoreKit();
    Flight.reset();
    bAutoExit = false;
    TrackedBike = -1;
    RouteMode = -1;
    bRide = false;
    Train->phase = nl::S8::Gone;
    StationPath = -1;
    Life->reset();
    Sim->metro.board(-1);
    Sim->place(p, Heading, H);
    ViewYaw = Heading;
    ViewPitch = -0.16;
    bViewSet = false;
    ViewIdle = 0;
    bFirst = false;
    if (Page != ENLPage::Play)
        Open(ENLPage::Play);
}

nl::Pose ANingliuMode::Destination(int Id) const {
    const auto onPitch = [](nl::sports::Site site) -> nl::Pose {
        const auto field = nl::sports::Field::get(site);
        return {field.world(0.0, field.length - 17.0), field.base, field.yaw};
    };
    static const nl::Pose Anchors[] = {{{-1171.5, 464.6}, 0.06, -1.42},
                                       {{-1084.6, 134.2}, 0.06, -1.376},
                                       {{-1524.6, 265.5}, 0.07, -0.161},
                                       {{-2373.1, 465.7}, 0.056, -0.12},
                                       {{-2550.4, 543.7}, 0.05, -0.28},
                                       {{-2828.7, 793.8}, 0.055, -0.52},
                                       {{-1733, 197.83}, 0.077, -1.704},
                                       {{-1233, 26.5}, 0.126, -0.15},
                                       {{-2734.1, 683.4}, 0.06, -1.83},
                                       {{-1912, 231.6}, 0.06, -0.13},
                                       {{-1894, 408}, 0.06, 0.40},
                                       {{-1934, 322}, 0.06, 0.18},
                                       {{-1376.082, 283.438}, 0.072, -0.1654},
                                       {{-1380.1, 298.45}, 0.06, -1.15},
                                       {{-1316.76, 94.21}, 0.055, -0.14888},
                                       {{-1880.73, 429.44}, 0.055, 2.546},
                                       {{-1767.845, 384.82}, 0.055, 1.42478},
                                       {{-1803.43, 392.34}, 0.055, 1.45715},
                                       nl::TrackTrial::at(12.0, 40.0),
                                       nl::feng::spawn(),
                                       {nl::feng::world(-0.45, 23.18), nl::feng::deck, -nl::feng::siteAngle},
                                       {nl::feng::world(-38.34, -60.0), nl::feng::deck, -nl::feng::siteAngle},
                                       nl::outdoor::spawn(0),
                                       nl::outdoor::spawn(1),
                                       nl::outdoor::spawn(2),
                                       {nl::hall::court(0.0, 6.0), 0.126, -nl::hall::angle},
                                       onPitch(nl::sports::Site::East),
                                       onPitch(nl::sports::Site::West),
                                       onPitch(nl::sports::Site::Main),
                                       {{-2604.29, 640.43}, 0.09, -1.7038},
                                       {{-2594.49, 814.25}, 0.09, -1.7038},
                                       {{-1999.5, 393.38}, 0.09, -1.749}};
    static_assert(UE_ARRAY_COUNT(Anchors) == nl::ui::LastDestination - nl::ui::FirstDestination + 1);
    int i = FMath::Clamp(Id, 0, int(UE_ARRAY_COUNT(Anchors)) - 1);
    auto D = Anchors[i];
    // The surveyed Wenda junction is below the old flat eastern approach.
    if (i == 6)
        D.h = City.ground(D.p, D.h).h;
    return D;
}

void ANingliuMode::Teleport(int Id) {
    if ((!bSandbox && !bTest) || NeedsExit())
        return;
    const int i = FMath::Clamp(Id, 0, nl::ui::LastDestination - nl::ui::FirstDestination);
    const auto D = Destination(i);
    if (bSandbox)
        FreeWarp(D, bCarry ? Sim->driving : -1);
    else
        SendTo(D.p, D.ang, D.h);
    if (i == 10)
        ViewPitch = 0.086;
    if (i == 11)
        ViewPitch = 0.128;
    if (i == 13)
        ViewPitch = 0.19;
    if (i == 14)
        ViewPitch = 0.264;
    if (i == 15)
        ViewPitch = 0.105;
    if (i == 16 || i == 17)
        ViewPitch = -0.065;
    ClearPin();
    Note(TEXT("自由漫游  ·  已到达选定地点"));
}

void ANingliuMode::ToggleScreen() {
    if (GEngine && GEngine->GameViewport)
        GEngine->GameViewport->HandleToggleFullscreenCommand();
}
