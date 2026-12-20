#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "NingliuScene.h"
#include "CampusCarry.h"
#include "CampusLife.h"
#include "Interior.h"
#include "BikeFleet.h"
#include "FreeTravel.h"
#include "SportsHall.h"
#include "CampusAction.h"
#include "CampusResponse.h"
#include "MeetingScene.h"
#include "ImpactView.h"
#include "CourtPlay.h"
#include "CourtScore.h"
#include "TeachingScene.h"
#include "Pathfinder.h"
#include "ParkRide.h"
#include "CampusJournal.h"
#include "TrackTrial.h"
#include "FieldSportsView.h"
#include "CampusLessons.h"
#include "CampusDirectory.h"
#include "Term/Desk.h"
#include "OpticsBench.h"
#include "ChartBench.h"
#include "CampusStory.h"
#include "SoundClock.h"
#include "BagSession.h"
#include "PostureMenu.h"
#include "ContactSession.h"
#include "ObservationSession.h"
#include "CampusHandbook.h"
#include "CampusPortrait.h"
#include "CampusBusLook.h"
#include "CampusBusUI.h"
#include "BusRecovery.h"
#include "Input/CampusCommands.h"
#include "Arcade/KitView.h"
#include "NingliuMode.generated.h"

class SEditableTextBox;
class SWidget;
class ANingliuMode;
struct FNLInputFrame;

struct FNLHotspot {
    FVector2D Pos, Size;
    int Value = 0;
};
enum class ENLPage : uint8 {
    Home,
    Profile,
    Play,
    Map,
    Phone,
    Pause,
    Photo,
    Album,
    Help,
    Bikes,
    Scan,
    Inspection,
    TransitCard,
    Roam,
    Directory,
    Journal,
    Lesson,
    Bag,
    Repairs,
    Postures,
    Contacts,
    Observation,
    Story,
    Semester
};

struct FNLCameraSubject;

struct FNLStudent {
    FString Name = TEXT("林小满");
    int Gender = 0, Jacket = 0, Hair = 0, Pants = 0, Bag = 0, College = 0;
    bool Glasses = false;
};

struct FNLResident {
    FNLRig Body, Mount;
    int32 Stamp = 0;
    bool bVisible = false;
};

struct FNLGoal {
    nl::V Location;
    FString Label;
    double Height = 0;
    bool IsSet = false;
    int ParkingPost = -1;
};

UCLASS()
class NINGLIU_API ANingliuMode : public AGameModeBase {
    GENERATED_BODY()
public:
    ANingliuMode();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    FNLScene Scene;
    bool bPortrait = false;
    nl::CompanionFrame PortraitFriends;
    FString PortraitHint;
    bool CanFrameFriends() const;
    bool bQuietPhoto = false;
    bool CanPhotoStreet() const;
    void TogglePhotoStreet();
    void SelectCompany(int Pick);
    double PortraitYaw = 0.0, PortraitPitch = -0.11;
    bool CanPortrait() const;

    bool Portrait() const { return Page == ENLPage::Photo && bPortrait && CanPortrait(); }

    void BeginPortrait(bool Enabled);
    bool ObscuresLens(nl::Pose Walker) const;
    FNLCarry Carry;
    nl::CampusBag Bag;
    nl::BagSession BagUI;
    nl::PostureMenu PoseMenu;
    nl::PostureAccess PostureStatus(int Mode) const;
    bool LeavePosture();
    void PostureAction(int Code);
    nl::term::Semester Semester;
    nl::desk::View Desk;
    int AcademicMinute = -1;
    FString DeskMessage;
    bool bDeskError = false;
    nl::term::Moment AcademicTime() const { return Semester.at(int(CurrentTime())); }
    int SeatedCourse() const;
    nl::term::Stop CampusStop() const;
    bool MayWait() const;
    void SyncTermClock(bool NextDay = false);
    bool ClubResult(int Club);
    void OpenSemester();
    void SemesterAction(int Code);
    void ReadSemesterKeys(const FNLInputFrame& Keys);
    void DeskNote(const FString& Message, bool Error = false);
    void SaveSemester(const FString& Message);
    void MarkDestination(nl::term::Stop Stop, int Course = -1);
    void StudyAtDesk(int Code);
    void WorkAtDesk(int Code);
    void FriendsAtDesk(int Code);
    void ChangeDate(int Code);
    nl::CampusContacts Contacts;
    nl::ContactSession ContactUI;
    double ContactFarewell[3] = {};
    nl::ContactContext ContactContext() const;
    nl::ContactSpot ContactHere() const;
    nl::ContactSpot ContactActor(int Id, bool Group) const;
    bool SideGuideAllowed() const;
    void ResetContactUI();
    void ContactAction(int Code);
    void ContactMeet();
    void ContactRoute();
    nl::WeatherNotebook FieldBook;
    nl::ObservationSession FieldUI;
    nl::ObservationContext ObservationContext() const;
    void ObserveAction(int Code);
    void FieldRoute();
    void FieldTrackContact(int Code);
    void ContactSave();
    void ContactEventNotice(int Who, nl::ContactEvent Event);
    bool BagVisibleAllowed() const;
    nl::CampusBus Line;
    nl::BusRecovery BusRelief;
    nl::busui::State BusUI;
    FNLCampusBusLook BusLook;
    void BusAction(int Code);
    void BusEventResult(nl::CampusBus::Event Event);
    void CancelBus();
    FNLInterior Interior;
    nl::City City;
    nl::DamageField Damage;
    FNLBreakView BreakView;
    int RepairIndex = 0;
    int RepairVehicle() const;
    void RepairAction(int Code);
    int RepairType(int Index) const;
    FString RepairPlace(int Index) const;
    void DamageStep(double dt);
    bool MayRepair() const;
    void RepairSite();
    bool DriveImpact(const FString& Which, int* frames = nullptr);
    void BreakShot(const FString& Which);
    bool bBreakFraming = false;
    FVector BreakEye{}, BreakAim{};
    double CaptureFov = 66.0;
    TUniquePtr<nl::Run> Sim;
    TUniquePtr<nl::S8> Train;
    TUniquePtr<nl::CampusLife> Life;
    std::vector<nl::LifeActor> Roadside;

    const nl::LifeActor* Displaced(int index) const {
        if (index < 0 || index >= int(Roadside.size()))
            return nullptr;
        const auto& a = Roadside[index];
        return a.reaction.active || a.reaction.returning ? &a : nullptr;
    }

    TUniquePtr<nl::Pathfinder> Navigator;
    nl::BikeFleet Bikes;
    nl::FreeTravel Flight;
    nl::FreeKit Kit;
    FNLKitView KitView;
    void Equip(nl::Gear Gear);
    bool ReadKitKeys(const FNLInputFrame& Keys, nl::Commands& Cmd);
    void StoreKit();
    void ResolveKitContacts();
    nl::TeachingPlan School;
    FNLImpactView Bump;
    nl::Action Action;
    nl::ActionInput Gesture;
    nl::Conduct Record;
    nl::CampusResponse Response;
    void DrawResponse();
    nl::Pose ResponseTarget() const;
    void AdvanceResponse(double Dt);
    FNLMeetingScene Meeting;
    nl::CourtPlay Court;
    UProceduralMeshComponent* CourtBall = nullptr;
    UProceduralMeshComponent* CourtDisplay = nullptr;
    nl::score::State DisplayedScore;
    bool bCourtHeld = false, bCourtTap = false;
    void ToggleCourt();
    void CourtTick(double Dt, nl::Commands& cmd);
    void DrawCourt();
    bool CourtCamera(double Dt);
    FNLRig Partner;
    void Practice(bool Restart = false);
    void MeetInput(bool Advance, double Dt);
    void AfterContact(double Dt);
    bool ActionsAllowed() const;
    void SampleContact(FNLRig& Rig, nl::Role Kind, uint32 Id, nl::Pose At);
    void ActionPose(FNLRig& Rig, nl::Pose At, bool bOpponent = false);
    void CastPartner();
    FString RoleName(nl::Role Kind) const;
    FNLSchoolScene Lessons;
    bool bElevator = false, bTightCamera = false;
    int GuidedRoom = -1;
    double SchoolSeatTime = 0.0;
    int SchoolDoor() const;
    void EnterSchool(int Site);
    void LeaveSchool(bool ToStreet = true);
    void SchoolAction(int Code);
    void SchoolCamera(double Dt);
    void SchoolUpdate(double Dt, nl::Commands Cmd);
    FString SchoolName(int Id = -1) const;
    FString RoomLabel(int Id, bool Short = false) const;
    FString SchoolHint() const;
    bool bCarry = true, bFramePicker = false;
    int32 FramePage = 0;
    void EnableFreedom();
    void FreeWarp(nl::Pose Target, int Vehicle, bool Air = false);
    void ToggleFlight();
    void ResetChallenge();
    void FreeAction(int Code);
    std::vector<nl::V> Route;
    nl::V RouteStart{}, RouteGoal{};
    double RouteLength = 0, RouteTime = -100, RouteHeight = 0, RouteStartH = 0;
    double ScanEnd = 0, PhotoRequestTime = 0, AutoProgress = 0, AutoLastD = 1.0e9;
    int RouteMode = -1, BikeSelect = 0, ScanId = -1, TrackedBike = -1, AutoLastIndex = -1;
    bool bAutoExit = false;
    FNLRig People[2], Roommates[3], Preview[2];
    TArray<FNLRig> Cars, TrainCars;
    TMap<FString, TArray<FNLResident>> Pools;
    ENLPage Page = ENLPage::Home, Previous = ENLPage::Play;
    FNLStudent Person;
    FString Status, Toast, QuestLine, PhotoFile, Scenario, TestDir;
    FNLGoal Goal, Pin, AfterParking;
    nl::ParkRide Transfer;
    nl::story::Issue Edition;
    int Tray = -1, StoryPanel = 0, StoryCursor = 0, HistoryPage = 0;
    bool bStoryMistake = false;

    bool StoryLive() const { return bGameStarted && !bSandbox && QuestStep >= 3; }

    bool InFinale() const { return Page == ENLPage::Story && StoryPanel == 3; }

    int StorySite() const;
    FNLGoal StoryGoal() const;
    FString StoryTask() const;
    FString StoryLabel() const;
    FString StoryChoice(int Index) const;
    int StoryOptions() const;
    void StoryAction(int Code);
    void StoryDone(bool announce = true);
    bool StoryGather();
    void StoryTick();
    void StoryPrompt(int Choice = 0);
    void PlayFinale(bool replay);
    FString SocialHint() const;
    void SocialAction(int Code);
    nl::CampusJournal Journal;
    nl::TrackTrial Track;
    nl::sports::Match Sports;
    nl::sports::Input SportKeys;
    FNLFieldSportsView SportView;
    bool FieldAction(int Choice);
    void FieldBefore(nl::Commands& Cmd);
    void FieldAfter(double Dt);
    nl::CampusLessons WeatherLessons;
    nl::LessonSession WeatherClass;
    int32 ChartPoint = 3;
    int32 BeamAngle = 30; // Transient. Experimenting never changes a submitted answer.
    void LessonAction(int Code);
    int JournalIndex = 0, JournalAlert = -1, LookPercent = 100;
    double JournalUntil = 0.0;

    bool JournalLive() const { return bGameStarted && !bSandbox; }

    void RecordVisit(nl::Footprint Entry);
    void JournalStep();
    int JournalImage() const;
    bool bJournalAlbum = false, bJournalPhone = false;
    void JournalAction(int Code);
    void ReadLookSetting();
    void AdjustLook(int Delta);
    void TurnView(double Dx, double Dy, double Dt);
    bool RailFlyby() const;
    double CabinPan() const;
    void NextRailCamera();
    bool bFoundBike = false, bReturnLater = false;

    bool TrackingRecovery() const { return Bikes.onQuest() && !bReturnLater; }

    bool CanPauseRecovery() const {
        return !bSandbox && Sim && Bikes.onQuest() && Sim->driving != nl::BikeFleet::own && Sim->escort < 0 &&
               !Bikes.toss.active() && !Record.inside();
    }

    int SharedChoice() const { return Bikes.nearest(*Sim, -1, TrackedBike); }

    void ClearPin();
    void ResumeWalk();
    void TrackRecovery(bool Active);
    bool AtStop() const;

    bool HasTransfer() const { return Transfer.post >= 0 && Goal.IsSet && Goal.ParkingPost == Transfer.post; }

    double Seconds = 0, PhaseSeconds = 0, ToastTime = 0, LastSave = 0, WorldTime = 0;
    double ViewYaw = 0, ViewPitch = -0.173, Zoom = 1, ViewIdle = 0, PhotoFov = 62, KeyDelay = 0;
    double Weather = 0, TargetWeather = 0, AnnouncementTime = 0, MapSize = 1775;
    bool bSportsMap = false;
    nl::V CampusMapCenter{};
    double CampusMapSize = 1850.0;
    nl::StepClock Foot;
    bool bAudioCheck = false;
    void AudioProbe();
    double DeltaFrame = 0.016, Passed = 0, SoundVolume = 0.73, HintTime = 0, RailStartWorld = 0;
    double RailPan = 0, RailPitch = 0.04, CameraPulse = 0, Probe = 0;
    bool bRailManual = false;
    nl::V MapCenter{-1920, 414}, MapCursor{}, CameraAt{};
    int Quality = 2, PageChoice = 0, Section = 0, OnRoute = 0, StationPath = -1, QuestStep = 0, PassedGate = 0;
    int AlbumIndex = 0, WeatherMode = 0, CameraStyle = 0, PhotoCount = 0, LastHour = 16;
    int32 SampleCount = 0, TestIndex = 0, TestFrame = 0, GoalPart = 0, RenderStamp = 0;
    bool bRide = true, bSandbox = false, bFirst = false, bReady = false, bTest = false, bHasSave = false,
         bInputName = false, bLights = false;
    bool bHUD = true, bFast = false, bViewSet = false, bManualLook = false, bLastLeft = false,
         bGameStarted = false, bPausedStory = false;
    bool bPreview = false, bIntroAnnounced = false, bPhotoDelay = false, bEntering = false, bMusic = true,
         bGuide = true;
    FVector SmoothEye = FVector::ZeroVector, FocusVisual = FVector::ZeroVector;
    int32 ChaseVehicle = -1;
    nl::V ChaseFocus{};
    FVector2D Cursor{-1, -1}, LastCursor{-1, -1};
    TArray<FNLHotspot> Clicks;
    TArray<FString> TestShots, AlbumFiles;
    UPROPERTY(Transient)
    TObjectPtr<class UTexture2D> PersonalPhoto;
    UPROPERTY(Transient)
    TObjectPtr<class UTexture2D> AerialPhoto;
    static constexpr int AerialCount = 49;

    int AlbumTotal() const { return AlbumFiles.Num() + AerialCount; }

    FString PhotoDirectory() const;
    void SelectPhoto(int Which);
    void RefreshAlbum();
    FString IssuePhoto;
    UPROPERTY(Transient)
    TObjectPtr<class UTexture2D> PrintPhoto;
    void PrepareIssuePhoto();
    int32 Hover = -1;
    TSharedPtr<SEditableTextBox> TextEntry;
    TSharedPtr<SWidget> NameOverlay;
    FString StoryBackup, VerificationSlots, ConfirmMessage;
    bool bConfirmJourney = false;
    FString SaveDirectory() const;
    bool HasSavedJourney() const;
    void BeginJourney(bool bReplace);
    FString SaveText() const;
    bool LoadText(const FString& Text, bool bValidateOnly = false);
    bool Save(bool bFeedback = false);
    bool Resume();
    void Sandbox();
    void Profile(int row, int delta = 1);
    void ApplyLook();
    void Start(bool bSkip);
    void Open(ENLPage NewPage);
    nl::handbook::Bookmark<ENLPage> Handbook;
    nl::handbook::Focus ManualFocus() const;
    void ManualAction(int Code);
    void MenuPointer();
    void Note(FString Text, double Duration = 3.0);
    void Interact();
    bool TapFare();
    bool NeedsExit();
    void UpdateAccess();
    void ResetOnFoot();
    int GuardHere() const;
    bool CanMarkBay(int Post) const;
    void ParkByGate();
    void Inspect(bool Confirm);
    void RushGate();
    void SlipGate();
    void FenceRoute();
    void LiftBike(bool Release);
    void GateChallenge();
    FString GateName(int Index) const;
    FString TripStation(int Id) const;
    void Board(int Target, int Dir);
    void SendTo(nl::V P, double Heading, double H = 0.065);
    nl::Pose Destination(int Id) const;
    void Teleport(int Id);
    void NewCar(int Type);
    enum class EPhotoFinish : uint8 {
        Poll,
        Cancel,
        SkipImage
    };
    FString PhotoProblem, PhotoPending;

    bool ViewingIssue() const {
        return Page == ENLPage::Story && StoryPanel == 2 && Edition.done() && StoryLive();
    }

    bool CanSkipPhoto() const {
        return Page == ENLPage::Photo && !bPhotoDelay && !PhotoProblem.IsEmpty() && bPausedStory &&
               QuestStep < 3 && CanMeetFriends();
    }

    void Capture();
    void FinishPhoto(EPhotoFinish How = EPhotoFinish::Poll);
    void BikeAction(int Id);
    void BikeResult(const char* Result);
    void BikeNotice();
    void ParkDriving();
    void RouteUpdate();
    void ExitAssist(double Dt, nl::Commands& Commands);
    void MarkBike(int Id);
    void AdvanceGameplay(double Dt, nl::Commands Cmd);
    void ValidateGameplay();
    void Act(int Code, bool FineLook = false);
    void ReadInput(double Dt, nl::Commands& Commands);
    void UpdateMission();
    void UpdateVisuals(double Dt);
    void Ambient(double Dt);
    void UpdateAudio(double Dt);
    void UpdateCamera(double Dt);
    void EditName(bool Begin);
    // Fixed-step, offscreen captures. Only enabled inside an isolated -NingTest run.
    bool bFilm = false, bFilmProof = false, bFilmHide = false;
    int32 FilmFrame = 0;
    static constexpr int FilmRate = 30;
    void FilmTest();
    bool bBreakFilm = false, bTrailer = false, bKitFilm = false;
    void KitFilm();
    int TourReel = 0, TourPanel = 0;
    void TourFilm();
    void TrailerFilm();
    void ArchitectureFilm();
    nl::V FilmSurface{}, FilmNormal{};
    nl::WeatherReading FilmReading{};
    void BreakFilm();
    void AutomatedTest();
    void LocationShot(const FString& Shot);
    void SetTestShot(const FString& Shot, bool bStageOverlay = false);
    bool BeginImpact(int Vehicle, nl::ImpactKind Kind, int Sample = 0, double Lead = 1.8, double Sweep = 0.0);
    void ImpactShot(const FString& Shot);
    void ToggleScreen();
    FString AreaName() const;
    FString Clock() const;
    FString Hint() const;
    FString CollegeName() const;
    FString RouteHint() const;
    bool IsAtStation() const;

    bool OnMainMap() const { return Page == ENLPage::Map; }

    bool NearStory() const;

    bool CanMeetFriends() const {
        return Sim && !bSandbox && !bRide && !Line.state.aboard && Sim->driving < 0 && !School.active() &&
               !Bikes.toss.active() && NearStory();
    }

    double CurrentTime() const { return Sim ? Sim->skytime : 992; }

    // The story starts at 16:32. Only the sandbox can change the clock.
    // Do not re-open the appointment window when local time wraps at midnight.
    bool LateForPhoto() const { return !bSandbox && (CurrentTime() > 1050.0 || WorldTime > 580.0); }

    APlayerController* PC() const;

private:
    void GuideTo(nl::V pos, const TCHAR* Title, double h = 0.09);
    void RefreshTrackedBike();
    void GuideRecovery(nl::V p);
    void GuideStationExit(const nl::Pose& f);
    void GuideArrival(const nl::Pose& f);

    bool AdvanceBus(double delta);
    bool PrepareActions(double delta, nl::Commands& cmd);
    void AdvanceOutdoors(double delta, nl::Commands& cmd);
    void ResolveMovement(double delta, bool acting);
    void AdvanceTrack(double delta);

    void PlaceCamera(FVector Eye, FVector Aim, double Fov, double Roll = 0.0);
    double ClearArm(const nl::Pose& Pivot, const nl::Pose& Desired, double Radius) const;
    void FinaleCamera();
    void SparringCamera(double Dt);
    void PortraitCamera();
    void BusCamera();
    void RailCamera();
    void BikeTossCamera();
    void FirstPersonCamera(const FNLCameraSubject& Subject);
    void FollowCamera(const FNLCameraSubject& Subject, double Dt, int PreviousChase);

    void MenuAction(int Code);
    void BagAction(int Code);
    void TopUpCard();
    void StartFreeRoam();
    void WarpToPin();
    int EntranceAtCursor(double LabelDistance) const;
    void PinMapCursor();
    void QuickItem(int Code);
    void ReadPhotoKeys(const FNLInputFrame& Keys);
    void ReadMenuKeys(const FNLInputFrame& Keys, double Dt);
    void ReadStoryKeys(const FNLInputFrame& Keys);
    void ReadRepairKeys(const FNLInputFrame& Keys);
    void ReadBagKeys(const FNLInputFrame& Keys);
    void ReadLessonKeys(const FNLInputFrame& Keys);
    void ReadJournalKeys(const FNLInputFrame& Keys);
    void ReadDirectoryKeys(const FNLInputFrame& Keys);
    void ReadRoamKeys(const FNLInputFrame& Keys);
    void ReadHomeKeys(const FNLInputFrame& Keys);
    void ReadProfileKeys(const FNLInputFrame& Keys);
    void ReadTransitCardKeys(const FNLInputFrame& Keys);
    void ReadInspectionKeys(const FNLInputFrame& Keys);
    void ReadBikesKeys(const FNLInputFrame& Keys);
    void ReadAlbumKeys(const FNLInputFrame& Keys);
    void ReadPauseKeys(const FNLInputFrame& Keys);
    void ReadPhoneKeys(const FNLInputFrame& Keys);
    void ReadMapKeys(const FNLInputFrame& Keys, double Dt);

    void ReadPlayKeys(const FNLInputFrame& Keys, nl::Commands& Cmd);
    void ReadTraversalKeys(const FNLInputFrame& Keys, nl::Commands& Cmd);
    void ReadMeetingKeys(const FNLInputFrame& Keys, nl::Commands& Cmd, double Dt);
    void ReadTossKeys(const FNLInputFrame& Keys);
    void ReadSportKeys(const FNLInputFrame& Keys, nl::Commands& Cmd);
    bool ReadFreeKeys(const FNLInputFrame& Keys);
    void ReadClassroomKeys(const FNLInputFrame& Keys, nl::Commands& Cmd);
    void ReadTravelKeys(const FNLInputFrame& Keys, nl::Commands& Cmd);
};

UCLASS()
class NINGLIU_API ANingliuHUD : public AHUD {
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    UPROPERTY(Transient)
    TObjectPtr<class UFont> RuntimeFont;
};
