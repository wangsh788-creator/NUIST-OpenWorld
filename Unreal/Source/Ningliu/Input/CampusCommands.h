#pragma once

// 键盘、鼠标热区和离屏回放共用这套编号。已有编号保持不变，带下标的菜单要保留连续区间。
namespace nl::ui {

// 界面和旅程
inline constexpr int NewProfile = 0;
inline constexpr int ContinueJourney = 1;
inline constexpr int Handbook = 2;
inline constexpr int QuitGame = 3;
inline constexpr int ResumePlay = 4;
inline constexpr int OpenMap = 5;
inline constexpr int Phone = 6;
inline constexpr int SaveAndGoHome = 7;
inline constexpr int BeginJourney = 8;
inline constexpr int Title = 9;
inline constexpr int Camera = 10;
inline constexpr int SaveJourney = 11;
inline constexpr int ToggleSandbox = 12;
inline constexpr int NextWeather = 13;
inline constexpr int TwoHoursLater = 14;
inline constexpr int TwoHoursEarlier = 15;
inline constexpr int NextQuality = 16;
inline constexpr int NextVolume = 17;
inline constexpr int ToggleMusic = 18;
inline constexpr int Album = 19;
inline constexpr int ToggleFullscreen = 20;
inline constexpr int CloseHandbook = 21;
inline constexpr int ClearMarker = 22;
inline constexpr int TeleportToMarker = 23;
inline constexpr int ToggleGuide = 24;
inline constexpr int PauseClock = 25;
inline constexpr int PreviousPhoto = 26;
inline constexpr int NextPhoto = 27;
inline constexpr int LeaveSandbox = 28;
inline constexpr int StartRoaming = 29;
inline constexpr int LeaveTrain = 30;
inline constexpr int MarkAtCursor = 31;
inline constexpr int CloseMap = 32;
inline constexpr int SpawnCar = 33;
inline constexpr int SpawnBus = 34;
inline constexpr int SpawnBike = 35;
inline constexpr int ToggleHUD = 36;
inline constexpr int Pause = 37;
inline constexpr int CloseAlbum = 38;

// 自有车、共享车和取车任务
inline constexpr int Bikes = 40;
inline constexpr int OwnBike = 41;
inline constexpr int SharedBike = 42;
inline constexpr int RideBike = 43;
inline constexpr int LocateBike = 44;
inline constexpr int ScanBike = 45;
inline constexpr int UnlockBike = 46;
inline constexpr int AnotherBike = 47;
inline constexpr int ToggleRecovery = 48;
inline constexpr int BackToBikes = 49;
inline constexpr int Dismount = 50;
inline constexpr int RecoveryMap = 51;

// 确认框、校门、交通卡和手感
inline constexpr int CancelRestart = 52;
inline constexpr int ConfirmRestart = 53;
inline constexpr int ConfirmInspection = 54;
inline constexpr int RushGate = 55;
inline constexpr int GateChallenge = 56;
inline constexpr int TransitCard = 57;
inline constexpr int TopUp = 58;
inline constexpr int TapFare = 59;
inline constexpr int ParkByGate = 60;
inline constexpr int LookSlower = 61;
inline constexpr int LookFaster = 62;
inline constexpr int ResetLook = 63;

// 连续编号按控件或地点的下标偏移
inline constexpr int ProfileNext = 100;
inline constexpr int ProfilePrevious = 110;
inline constexpr int FirstDestination = 200;
inline constexpr int WeatherPlaza = 202;
inline constexpr int Library = 203;
inline constexpr int OldGate = 210;
inline constexpr int Garage = 212;
inline constexpr int Gym = 214;
inline constexpr int WeatherValley = 215;
inline constexpr int WenchangStairs = 216;
inline constexpr int WenchangDrive = 217;
inline constexpr int FirstExtraDestination = 220;
inline constexpr int LastDestination = 221;
inline constexpr int FirstShortcut = 300;

// 自由漫游
inline constexpr int Roam = 400;
inline constexpr int ToggleFlight = 401;
inline constexpr int CarryVehicle = 402;
inline constexpr int ReturnOnFoot = 403;
inline constexpr int RoamCar = 410;
inline constexpr int RoamBus = 411;
inline constexpr int RoamOwnBike = 412;
inline constexpr int RoamSharedBike = 413;
inline constexpr int RideMetro = 414;
inline constexpr int FirstTime = 420;
inline constexpr int LastTime = 425;
inline constexpr int FirstWeather = 430;
inline constexpr int LastWeather = 433;
inline constexpr int QuarterEarlier = 434;
inline constexpr int QuarterLater = 435;
inline constexpr int NextClockRate = 436;
inline constexpr int FirstFlightSpeed = 440;
inline constexpr int LastFlightSpeed = 442;
inline constexpr int UniversityStation = 450;
inline constexpr int XiejiadianStation = 451;
inline constexpr int Sparring = 452;
inline constexpr int Basketball = 453;
inline constexpr int Viewfinder = 460;

// 功能面板的入口
inline constexpr int FirstBuilding = 500;
inline constexpr int Directory = 510;
inline constexpr int LeaveBuilding = 511;
inline constexpr int FirstFloor = 520;
inline constexpr int FirstEntrance = 560;
inline constexpr int FirstBook = 570;
inline constexpr int LibraryCatalogue = 584;
inline constexpr int PreviousPage = 585;
inline constexpr int NextPage = 586;
inline constexpr int CloseReader = 587;
inline constexpr int LibraryGuide = 588;
inline constexpr int Journal = 600;
inline constexpr int CloseJournal = 601;
inline constexpr int TrackJournal = 602;
inline constexpr int JournalPhoto = 603;
inline constexpr int FirstStamp = 610;
inline constexpr int FirstLessonAnswer = 700;
inline constexpr int Contacts = 800;
inline constexpr int Observation = 850;
inline constexpr int Bag = 900;
inline constexpr int Postures = 940;

// 校园报修
inline constexpr int Repairs = 1460;
inline constexpr int RepairAll = 1461;
inline constexpr int CloseRepairs = 1462;
inline constexpr int PreviousRepair = 1463;
inline constexpr int NextRepair = 1464;
inline constexpr int LocateRepair = 1465;
inline constexpr int ShowObstruction = 1466;

// 室友来信和校园小报
inline constexpr int Letters = 1700;
inline constexpr int CloseLetters = 1701;
inline constexpr int ReadIssue = 1702;
inline constexpr int PreviousLetter = 1703;
inline constexpr int NextLetter = 1704;
inline constexpr int ConfirmLetter = 1705;
inline constexpr int ReplayEnding = 1706;
inline constexpr int ChangeFieldSite = 1707;
inline constexpr int RereadLetters = 1708;
inline constexpr int FirstStoryChoice = 1710;
inline constexpr int SaveIssue = 1714;

inline constexpr int profileFields = 8;
inline constexpr int shortcutCount = 10;

constexpr bool isBike(int code) {
    return code >= Bikes && code <= RecoveryMap;
}
constexpr bool isLook(int code) {
    return code >= LookSlower && code <= ResetLook;
}

} // namespace nl::ui
