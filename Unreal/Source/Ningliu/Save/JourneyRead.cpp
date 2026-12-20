#include "NingliuMode.h"
#include "BankReturn.h"
#include "MingdeReturn.h"
#include "JourneyBag.inl"
#include "JourneyLearning.inl"
#include "JourneyTerm.inl"
#include "JourneyContacts.inl"
#include "JourneyField.inl"
#include "JourneyBreaks.inl"
#include "JourneyPursuit.inl"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/Paths.h"

namespace {
nl::Pose ReadPose(const FJsonObject& Obj) {
    return {{nl::clamp(Obj.GetNumberField(TEXT("x")), -6200, 2600),
             nl::clamp(Obj.GetNumberField(TEXT("z")), -3800, 4800)},
            nl::clamp(Obj.GetNumberField(TEXT("height")), -9, 90),
            nl::turn(Obj.GetNumberField(TEXT("bearing")))};
}

bool ValidPose(const TSharedPtr<FJsonObject>& Obj) {
    if (!Obj)
        return false;
    for (const TCHAR* Key : {TEXT("x"), TEXT("z"), TEXT("height"), TEXT("bearing")}) {
        double V = 0;
        if (!Obj->TryGetNumberField(Key, V) || !FMath::IsFinite(V))
            return false;
    }
    return true;
}

// 解析期间只写候选对象。主档校验、恢复备份和真正进入游戏走同一条读取路径。
struct FJourneyReader {
    const TSharedPtr<FJsonObject> Root;
    const TSharedPtr<FJsonObject>* PlayerData = nullptr;
    const TArray<TSharedPtr<FJsonValue>>* Vehicles = nullptr;
    double Version = 0;
    double ride = 0;
    FString SavedName;
    TUniquePtr<nl::Run> Restored;
    nl::BikeFleet Fleet;
    nl::TeachingPlan inside;
    int guide = -1;
    nl::Conduct report;
    nl::CampusResponse pursuit;

    explicit FJourneyReader(const TSharedPtr<FJsonObject>& Document) : Root(Document) {}

    double Num(const TCHAR* Key, double Def = 0.0) const {
        double V = 0.0;
        return Root->TryGetNumberField(Key, V) && FMath::IsFinite(V) ? V : Def;
    }

    int Id(const TCHAR* Key, int Max, int Min = 0) const { return int(nl::clamp(Num(Key), Min, Max)); }

    bool ReadHeader() {
        Version = Num(TEXT("version"));
        if ((Version != 2 && Version != 3) || !Root->TryGetObjectField(TEXT("player"), PlayerData) ||
            !PlayerData || !PlayerData->IsValid() || !Root->TryGetArrayField(TEXT("vehicles"), Vehicles) ||
            !Vehicles)
            return false;
        return true;
    }

    bool ReadFleet(const nl::City& City) {
        Restored = MakeUnique<nl::Run>(City);
        Fleet.init(*Restored);
        if (Vehicles->Num() != (Version == 2 ? 10 : int(Restored->cars.size())))
            return false;
        Restored->driving = Id(TEXT("driving"), Vehicles->Num() - 1, -1);
        if (Version == 3) {
            FString Data;
            if (!Root->TryGetStringField(TEXT("bikeFleet"), Data) ||
                !Fleet.decode(TCHAR_TO_UTF8(*Data), *Restored))
                return false;
        } else if (Fleet.valid(Restored->driving) && Restored->driving != nl::BikeFleet::own)
            Fleet.scanned = Restored->driving;
        if (!ValidPose(*PlayerData))
            return false;
        for (const auto& Value : *Vehicles) {
            if (!Value || Value->Type != EJson::Object || !ValidPose(Value->AsObject()))
                return false;
        }
        if (!Root->TryGetStringField(TEXT("name"), SavedName) || SavedName.TrimStartAndEnd().IsEmpty())
            return false;
        return true;
    }

    bool CheckRide() {
        // Waiting has no automatic transition with a passenger aboard. A closed
        // door or a missing train there would permanently strand a resumed rider.
        ride = Num(TEXT("ride"));
        if (ride != 0.0 && ride != 1.0)
            return false;
        if (ride == 1.0) {
            const double phase = Num(TEXT("phase"), -1.0);
            const double door = Num(TEXT("railDoor"), -1.0);
            if (Restored->driving >= 0 || phase < 0.0 || phase >= double(nl::S8::Gone) ||
                std::floor(phase) != phase || door < 0.0 || door > 1.0 ||
                (phase == double(nl::S8::Waiting) && door <= 0.87))
                return false;
        }
        return true;
    }

    bool ReadBuilding() {
        // Additive fields. Old journeys start with no selected book. Reject
        // malformed bookmarks before touching any part of the live journey.
        auto bookmark = [&](const TCHAR* key, int fallback, int count) {
            if (!Root->HasField(key))
                return fallback;
            const double value = Num(key, -1.0);
            return value >= 0.0 && value < count && std::floor(value) == value ? int(value) : -2;
        };
        inside.card.title = bookmark(TEXT("libraryTitle"), -1, nl::library::books);
        inside.card.pages = bookmark(TEXT("libraryPages"), 0, nl::library::all + 1);
        inside.card.finished = bookmark(TEXT("libraryRead"), 0, nl::library::all + 1);
        const int north = bookmark(TEXT("libraryNorth"), 0, 2);
        if (north < 0 || !inside.card.valid() || (inside.card.title < 0 && inside.card.finished))
            return false;
        FString switches;
        if (Root->TryGetStringField(TEXT("roomControls"), switches)) {
            if (switches.Len() > int(inside.states.size()))
                return false;
            for (int j = 0; j < switches.Len(); ++j) {
                const int code = switches[j] - TCHAR('0');
                if (code < 0 || code > 9)
                    return false;
                inside.states[j] = {code % 5 - 1, code >= 5};
            }
        }
        if (Root->HasField(TEXT("schoolSite"))) {
            if (Restored->driving >= 0 || Num(TEXT("ride")) != 0.0)
                return false;
            const int site = Id(TEXT("schoolSite"), nl::planSites, -1);
            if (site < 0 || site >= nl::planSites)
                return false;
            const auto& wing = nl::teachingSite(site);
            int floor = Id(TEXT("schoolFloor"), wing.levels, -1);
            if (floor < 0 || floor >= wing.levels)
                return false;
            inside.enter(site, floor);
            inside.between = int(nl::clamp(Num(TEXT("schoolSteps"), -1.0), -1.0, 8.0));
            const int seat = int(nl::clamp(Num(TEXT("schoolSeat"), -1.0), -1.0, double(inside.chairs.size())));
            const auto saved = ReadPose(**PlayerData);
            const nl::V local{Num(TEXT("schoolX"), 999.0), Num(TEXT("schoolZ"), 999.0)};
            if ((wing.world(local) - saved.p).size2() > 0.0001)
                return false;
            if (inside.between >= 0 && (inside.between + 1 >= wing.levels ||
                                        (inside.between != floor && inside.between + 1 != floor) || seat >= 0 ||
                                        local.z <= inside.start || local.x >= inside.stairEnd()))
                return false;
            inside.pos = local;
            const nl::V aisle{Num(TEXT("aisleX"), 999.0), Num(TEXT("aisleZ"), 999.0)};
            const int layout = bookmark(TEXT("mingdeLayout"), 0, 3);
            if (layout < 0 || (Root->HasField(TEXT("mingdeLayout")) && (!layout || !inside.mingde())))
                return false;
            inside.northMingde = layout == 2;
            if (inside.mingde() && !layout) {
                if (!nl::mingde::migrate(inside, local, aisle, seat))
                    return false;
            } else if (seat >= 0) {
                inside.pos = aisle;
                if (!inside.restoreAisle(inside.pos) || !inside.sit(seat) ||
                    (inside.pos - local).size2() > 0.0001)
                    return false;
            } else if (!inside.restoreAisle(inside.pos))
                return false;
            inside.facing = nl::turn(saved.ang);
            inside.smoothHeight = inside.ground(inside.pos);
            guide = int(nl::clamp(Num(TEXT("roomGoal"), -1.0), -1.0, double(inside.rooms.size() - 1)));
        }
        if (Root->HasField(TEXT("mingdeLayout")) && !inside.mingde())
            return false;
        if (north && !inside.library())
            return false;
        inside.card.north = north != 0;
        return true;
    }

    bool ReadConduct() {
        if (Root->HasField(TEXT("conduct"))) {
            auto field = [&](const TCHAR* Key) {
                const double v = Num(Key, -1.0);
                return v >= 0.0 && v < 10000.0 && std::floor(v) == v ? int(v) : -1;
            };
            report.stage = nl::Conduct::Stage(field(TEXT("conduct")));
            report.school = field(TEXT("citations"));
            report.visits = field(TEXT("visits"));
            report.whom = nl::Role(field(TEXT("involved")));
            report.when = Num(TEXT("meetingTime"), -1.0);
            const int desk = field(TEXT("meetingPolice"));
            report.police = desk == 1;
            report.local = {Num(TEXT("meetingX"), 9.0), Num(TEXT("meetingZ"), 9.0)};
            report.yaw = nl::turn(Num(TEXT("meetingYaw")));
            if (!report.valid() || desk < 0 || desk > 1 || !report.count())
                return false;
            if (report.pending() &&
                (Restored->driving >= 0 || Num(TEXT("ride")) != 0.0 || inside.seat >= 0 || inside.between >= 0))
                return false;
        }
        return nl::pursuit_save::Read(*Root, report, pursuit);
    }

    void RestoreRecords(ANingliuMode& Mode) {
        Mode.Record = report;
        Mode.Response = MoveTemp(pursuit);
        Mode.Track = {};
        Mode.Track.restoreBest(nl::clamp(Num(TEXT("ovalPB")), 0.0, 999999.0));
        Mode.Sports = {};
        Mode.SportKeys = {};
        Mode.Sports.records = nl::sports::Records::fromArchive(
            Num(TEXT("fengPenalties")), Num(TEXT("mainPenalties")), Num(TEXT("fengDrillPB")),
            Num(TEXT("mainDrillPB")), Num(TEXT("fengSprintPB")), Num(TEXT("eastPenalties")),
            Num(TEXT("westPenalties")), Num(TEXT("eastDrillPB")), Num(TEXT("westDrillPB")));
        Mode.Court.stop();
        Mode.Action.stop();
        Mode.Gesture = {};
        Mode.bCourtTap = Mode.bCourtHeld = false;
        Mode.School = std::move(inside);
        Mode.bTightCamera = Mode.bElevator = false;
        Mode.GuidedRoom = guide;
        Mode.Lessons.Dirty = true;
    }

    void RestoreStudent(ANingliuMode& Mode) {
        Mode.Person.Name = SavedName.Left(12);
        Mode.Person.Gender = Id(TEXT("gender"), 1);
        Mode.Person.Hair = Id(TEXT("hair"), 3);
        Mode.Person.Jacket = Id(TEXT("jacket"), 7);
        Mode.Person.Bag = Id(TEXT("bag"), 5);
        Mode.Person.Pants = Id(TEXT("pants"), 3);
        Mode.Person.Glasses = Id(TEXT("glasses"), 1) != 0;
        Mode.Person.College = Id(TEXT("college"), 9);
        Mode.QuestStep = Id(TEXT("quest"), 3);
        Mode.PassedGate = Id(TEXT("gate"), 2);
        Mode.PhotoCount = Id(TEXT("photoCount"), 99999);
    }

    void RestoreVehicles(ANingliuMode& Mode) {
        for (int j = 0; j < Vehicles->Num() && j < (int)Mode.Sim->cars.size(); j++) {
            const auto& Value = (*Vehicles)[j];
            if (Value->Type != EJson::Object)
                continue;
            auto& Car = Mode.Sim->cars[j];
            Car.pose = ReadPose(*Value->AsObject());
            Car.sunk = Mode.City.ground(Car.pose.p, Car.pose.h).wet && Car.pose.h < -0.79;
            if (Version == 3) {
                const auto& Obj = Value->AsObject();
                const TSharedPtr<FJsonObject>* Base = nullptr;
                if (Obj->TryGetObjectField(TEXT("home"), Base) && Base && ValidPose(*Base))
                    Car.home = ReadPose(**Base);
                auto Field = [&](const TCHAR* Key, double limit) {
                    double V = 0;
                    return Obj->TryGetNumberField(Key, V) && FMath::IsFinite(V) ? nl::clamp(V, -limit, limit)
                                                                                : 0.0;
                };
                Car.speed = Field(TEXT("speed"), 75);
                Car.slide = Field(TEXT("slide"), 45);
                Car.spin = Field(TEXT("spin"), nl::tau);
                Car.vert = Field(TEXT("vert"), 170);
                Car.pitch = Field(TEXT("pitch"), 0.85);
                Car.roll = Field(TEXT("roll"), 0.8);
                Car.steer = Field(TEXT("steer"), 2.0);
                Car.steerYaw = Field(TEXT("steerYaw"), 20.0);
                Obj->TryGetBoolField(TEXT("brake"), Car.braking);
                Obj->TryGetBoolField(TEXT("air"), Car.air);
                Car.vel = nl::front(Car.pose.ang) * Car.speed + nl::right(Car.pose.ang) * Car.slide;
            }
        }
    }

    void RestorePlayer(ANingliuMode& Mode, const nl::Pose& Player) {
        Mode.Sim->driving = Id(TEXT("driving"), int(Mode.Sim->cars.size()) - 1, -1);
        if (Mode.Sim->driving < 0) {
            Mode.Sim->walking = {nl::clamp(Num(TEXT("walkX")), -9, 9), nl::clamp(Num(TEXT("walkZ")), -9, 9)};
            Mode.Sim->lift = nl::clamp(Num(TEXT("lift")), -80, 6);
            Mode.Sim->cadence = nl::turn(Num(TEXT("stride")));
            Mode.Sim->motion = nl::clamp(Num(TEXT("motion")), 0, 9);
            Mode.Sim->onFloor = Num(TEXT("grounded"), Mode.Sim->onFloor ? 1 : 0) > 0.5;
            // place() snaps a newly teleported player to a nearby floor. Preserve
            // the exact first or last airborne frame when reading a journey.
            if (!Mode.Sim->onFloor && Player.h > Mode.Sim->player.h)
                Mode.Sim->player.h = Player.h;
        }
        if (Mode.School.active())
            Mode.School.sync(*Mode.Sim);
        else if (Num(TEXT("waterfrontRevision")) < 1.0 && ride == 0.0 && Mode.Sim->driving < 0 &&
                 Mode.Sim->onFloor && !Mode.Sim->inWater) {
            auto shoulder = Mode.Sim->player;
            if (nl::bankReturn(Mode.City, shoulder))
                Mode.Sim->place(shoulder.p, shoulder.ang, shoulder.h);
        }
        if (Num(TEXT("waterfrontRevision")) < 1.0) {
            for (int j = 0; j < int(Mode.Sim->cars.size()); ++j)
                nl::bankVehicle(*Mode.Sim, j);
        }
        if (Num(TEXT("mingdeShopRevision")) < 1.0)
            nl::restoreMingdeStreet(*Mode.Sim, !Mode.School.active() && ride == 0.0);
    }

    void RestorePatrol(ANingliuMode& Mode) {
        Mode.Sim->duty = nl::clamp(Num(TEXT("watchClock")), 0.0, 86400.0);
        Mode.Sim->alerted = nl::City::currentPost(Num(TEXT("watchAlert"), -1.0));
        Mode.Sim->attention = nl::clamp(Num(TEXT("watchCooldown")), 0.0, 1.65);
        const TSharedPtr<FJsonObject>* wall = nullptr;
        if (Mode.Bikes.stage == 2 && Root->TryGetObjectField(TEXT("wallGoal"), wall) && wall &&
            ValidPose(*wall)) {
            const auto dst = ReadPose(**wall);
            if (Mode.City.nearFence(dst.p, 2.8, dst.h) && !Mode.City.inCampusAt(dst.p, dst.h) &&
                !Mode.City.blocked(dst.p, dst.h, 0.38, 1.8)) {
                Mode.Bikes.wallGoal = dst;
                Mode.Bikes.wallRoute = true;
            }
        }
        const int escort = nl::City::currentPost(Num(TEXT("escort"), -1.0));
        const int side = Id(TEXT("escortSide"), 1, -1);
        if (escort >= 0 && side && Mode.Sim->driving == nl::BikeFleet::own) {
            const auto& g = Mode.City.guards[escort];
            if (g.nearby(Mode.Sim->focus().p, 8.2) &&
                ((g.internal() && Mode.Bikes.stage != 2 && g.depth(Mode.Sim->focus().p) * side >= -2.95) ||
                 (!g.internal() && Mode.Bikes.stage == 2 && side == 1))) {
                Mode.Sim->escort = escort;
                Mode.Sim->escortSide = side;
                if (!g.internal() && Mode.Bikes.stage == 2 && Num(TEXT("quietTime")) > 0.0) {
                    Mode.Sim->slipping = true;
                    Mode.Sim->rushLeft = nl::clamp(Num(TEXT("quietTime")), 0.01, 7.2);
                }
            }
        }
    }

    void RestoreClock(ANingliuMode& Mode) {
        if (Mode.Sim->driving >= 0)
            Mode.Sim->inWater = Mode.Sim->cars[Mode.Sim->driving].sunk;
        Mode.Sim->skytime = nl::clamp(Num(TEXT("time"), 992), 0.0, 1439.999);
        Mode.Sim->metres = Num(TEXT("walked"));
        Mode.Sim->driven = Num(TEXT("driven"));
        Mode.WorldTime = Num(TEXT("worldTime"));
        Mode.bFirst = Id(TEXT("first"), 1) != 0;
    }

    void RestoreTrain(ANingliuMode& Mode) {
        Mode.Scene.SyncRail(false, false);
        Mode.Foot.reset();
        Mode.AnnouncementTime = 0.0;
        Mode.Train->announcement = 0;
        Mode.bRide = Id(TEXT("ride"), 1) != 0;
        Mode.Train->target = Id(TEXT("stop"), 1);
        Mode.Train->direction = Num(TEXT("direction")) < 0 ? -1 : 1;
        Mode.Train->phase = nl::S8::Phase(Id(TEXT("phase"), 5));
        Mode.Train->position = Num(TEXT("railPosition"));
        Mode.Train->time = Num(TEXT("railTime"));
        Mode.Train->duration = std::max(0.05, Num(TEXT("railDur"), 24));
        Mode.Train->speed = Num(TEXT("railSpeed"));
        Mode.Train->door = Num(TEXT("railDoor"));
        Mode.Train->start = Num(TEXT("railStart"));
        Mode.Train->end = Num(TEXT("railEnd"));
        Mode.StationPath = Id(TEXT("stationPath"), 3, -1);
        Mode.OnRoute = Id(TEXT("step"), 64);
    }

    void RestorePass(ANingliuMode& Mode) {
        // An old save may predate tap-in. Reconstruct its side of the gates
        // from the avatar's elevation and position, never from the next waypoint.
        auto& pass = Mode.Sim->metro;
        const int zone = Mode.bRide || Mode.Sim->driving >= 0 ? -1 : Mode.City.paidSite(Mode.Sim->player);
        const bool active = Mode.bRide || zone >= 0;
        const int from = active ? int(nl::clamp(Num(TEXT("fareOrigin"), 2.0), 0.0, 2.0)) : -1;
        pass.board(from);
        pass.site = zone;
        pass.balance =
            int(nl::clamp(Num(TEXT("fareBalance"), nl::MetroPass::credit), 0.0, nl::MetroPass::ceiling));
        pass.arrears = Id(TEXT("fareArrears"), 1999998);
        pass.adjustments = Id(TEXT("fareAdjustments"), 999999);
        pass.settle();
        if (Root->HasField(TEXT("fareOrigin"))) {
            pass.journeys = Id(TEXT("journeys"), 999999);
            pass.lastOrigin = Id(TEXT("lastOrigin"), 2, -1);
            pass.lastExit = Id(TEXT("lastExit"), 1, -1);
            if (!Mode.bRide && Mode.Sim->driving < 0) {
                pass.bank = Id(TEXT("fareBank"), int(Mode.City.gates.size()) - 1, -1);
                pass.lane = Id(TEXT("fareLane"), 1, -1);
                pass.dir = Id(TEXT("fareDir"), 1, -1);
                pass.phase = nl::MetroPass::State(Id(TEXT("farePhase"), int(nl::MetroPass::Closing)));
                pass.time = Num(TEXT("fareTime"));
                pass.slide = Num(TEXT("fareSlide"));
                pass.crossed = Id(TEXT("fareCrossed"), 1) > 0;
                if (!pass.validFor(Mode.City, Mode.Sim->player))
                    pass.shut();
            }
        }
    }

    void RestoreView(ANingliuMode& Mode) {
        Mode.bGuide = Num(TEXT("guide"), 1.0) > 0.5;
        Mode.SoundVolume = nl::clamp(Num(TEXT("volume"), 0.73), 0.0, 1.0);
        Mode.bMusic = Id(TEXT("music"), 1) != 0;
        Mode.Quality = Id(TEXT("quality"), 2);
        Mode.ViewYaw = Num(TEXT("angle"));
        Mode.ViewPitch = Num(TEXT("pitch"));
        Mode.ViewIdle = 0;
        Mode.ClearPin();
        Mode.Goal = {};
        Mode.WeatherMode = 0;
        Mode.bReturnLater =
            Mode.Bikes.onQuest() && Mode.Sim->driving != nl::BikeFleet::own && Id(TEXT("recoveryLater"), 1) > 0;
        Mode.bAutoExit = false;
        Mode.AutoLastIndex = Mode.RouteMode = Mode.TrackedBike = Mode.ScanId = -1;
        Mode.ScanEnd = 0;
        Mode.Route.clear();
        Mode.bPhotoDelay = false;
        Mode.Zoom = nl::clamp(Num(TEXT("zoom"), 1), 0.61, 2.3);
        Mode.CameraStyle = Id(TEXT("camera"), 2);
        Mode.Weather = Mode.TargetWeather = nl::clamp(Num(TEXT("weather")), 0, 1);
        Mode.WeatherMode = Id(TEXT("weatherMode"), 3);
        Mode.bLights = Id(TEXT("lights"), 1) != 0;
        Mode.RailPan = nl::turn(Num(TEXT("railPan")));
        Mode.RailPitch = nl::clamp(Num(TEXT("railPitch"), 0.04), -1.22, 1.21);
        Mode.RailStartWorld =
            Mode.WorldTime - nl::clamp(Num(TEXT("rideElapsed"), Mode.Train->time), 0.0, 1.0e8);
        // Old saves used the pan angle as a proxy for manual mode. Keep
        // their first frame and let the next real input take over smoothly.
        const bool wasManual = Mode.CameraStyle != 0 || std::abs(Mode.RailPan) >= 0.05;
        Mode.bRailManual = Mode.bRide && Num(TEXT("railManual"), wasManual ? 1.0 : 0.0) >= 0.5;
    }

    void RestoreRoute(ANingliuMode& Mode) {
        FString Label;
        const TSharedPtr<FJsonObject>* Mark = nullptr;
        if (Root->TryGetStringField(TEXT("pinName"), Label) && Root->TryGetObjectField(TEXT("pin"), Mark) &&
            Mark && ValidPose(*Mark)) {
            auto pose = ReadPose(**Mark);
            Mode.Pin = {pose.p, Label.Left(32), pose.h, true};
            if (Mode.Pin.Label == TEXT("中苑操场") && (pose.p - nl::feng::origin).len() < 25.0)
                Mode.Pin = {nl::feng::entrance().p, TEXT("风云赛场"), nl::feng::entrance().h, true};
            if (Mode.Pin.Label == TEXT("自选地点") && (pose.p - nl::V{-2514.70843, 644.74058}).size2() < 144.0)
                Mode.Pin.Label = TEXT("中苑主田径场");
            // A named bay follows its post when roads are rebuilt. Ordinary map
            // pins, including older ones with no parkingPost, keep their position.
            const int post = nl::City::currentPost(Num(TEXT("parkingPost"), -1.0));
            if (post >= 0 && post < int(Mode.City.guards.size())) {
                const auto& guard = Mode.City.guards[post];
                if (!guard.internal())
                    Mode.Pin = {guard.bay, Label.Left(32), Mode.City.ground(guard.bay).h, true, post};
            }
            if (Mode.Pin.ParkingPost < 0)
                Mode.TrackedBike = Id(TEXT("trackedBike"), int(Mode.Sim->cars.size()) - 1, -1);
            else if (Root->TryGetStringField(TEXT("walkPinName"), Label) &&
                     Root->TryGetObjectField(TEXT("walkPin"), Mark) && Mark && ValidPose(*Mark)) {
                const auto foot = ReadPose(**Mark);
                Mode.AfterParking = {foot.p, Label.Left(32), foot.h, true};
            }
        }
    }

    void RestoreJournal(ANingliuMode& Mode) {
        Mode.JournalIndex = 0;
        Mode.JournalAlert = -1;
        Mode.JournalUntil = 0.0;
        nl::study_save::Read(*Root, Mode.QuestStep >= 3, Mode.Sim->metro.journeys, Mode.Journal,
                             Mode.WeatherLessons);
        Mode.Desk = {};
        Mode.DeskMessage.Reset();
        Mode.AcademicMinute = int(Mode.Sim->skytime);
        if (!nl::term_save::Read(*Root, Mode.AcademicMinute, Mode.Semester))
            UE_LOG(LogTemp, Warning, TEXT("N219 invalid semester data, continuing journey with a new term"));
        nl::contact_save::Read(*Root, Mode.Contacts);
        Mode.ResetContactUI();
        nl::field_save::Read(*Root, Mode.FieldBook);
        Mode.FieldUI.reset();
    }

    void RestoreIssue(ANingliuMode& Mode) {
        Mode.IssuePhoto.Reset();
        Mode.PrintPhoto = nullptr;
        if (Mode.QuestStep >= 3)
            Root->TryGetStringField(TEXT("issuePhoto"), Mode.IssuePhoto);
        if (Mode.IssuePhoto.Len() > 100 || Mode.IssuePhoto != FPaths::GetCleanFilename(Mode.IssuePhoto) ||
            !Mode.IssuePhoto.StartsWith(TEXT("NUIST-")) || !Mode.IssuePhoto.EndsWith(TEXT("-group.png")) ||
            Mode.IssuePhoto.Contains(TEXT(":")) || Mode.IssuePhoto.Contains(TEXT("..")))
            Mode.IssuePhoto.Reset();
        Mode.Edition = {};
        Mode.Tray = -1;
        Mode.StoryPanel = Mode.StoryCursor = Mode.HistoryPage = 0;
        Mode.bStoryMistake = false;
        const TArray<TSharedPtr<FJsonValue>>* issue = nullptr;
        if (Mode.QuestStep >= 3 && Root->TryGetArrayField(TEXT("firstIssue"), issue) && issue) {
            nl::story::Issue::Row row{};
            bool valid = issue->Num() == int(row.size());
            for (int j = 0; valid && j < int(row.size()); ++j) {
                const auto& item = (*issue)[j];
                double value = 0.0;
                valid = item && item->Type == EJson::Number && item->TryGetNumber(value) &&
                        FMath::IsFinite(value) && std::abs(value) < 1e6 && value == std::trunc(value);
                if (valid)
                    row[j] = int(value);
            }
            if (valid)
                Mode.Edition.load(row);
        }
        if (Mode.School.social()) {
            Mode.School.commonRoom.dim = Num(TEXT("commonLights")) == 1.0;
            if (nl::commons::kitchen(Mode.School.site))
                Mode.Tray = int(nl::clamp(Num(TEXT("tray"), -1.0), -1.0, 2.0));
            if (Mode.School.site == nl::commons::dining && Mode.Edition.beat == nl::story::Beat::Table)
                Mode.Tray = Mode.Edition.meal;
        }
    }

    void RestoreTrackersAndBag(ANingliuMode& Mode) {
        if (Mode.Contacts.tracked() >= 0 && Mode.FieldBook.tracked() >= 0)
            Mode.FieldBook.track(-1);
        nl::bag_save::Read(*Root, Mode.Bag);
        Mode.BagUI.reset();
    }

    void RestoreBus(ANingliuMode& Mode) {
        Mode.Line.restore({});
        Mode.BusUI = {};
        Mode.BusRelief.reset();
        const TArray<TSharedPtr<FJsonValue>>* bus = nullptr;
        if (Mode.Line.ready() && Root->TryGetArrayField(TEXT("eastLoop"), bus) && bus && bus->Num() == 6) {
            double v[6] = {};
            bool valid = true;
            for (int i = 0; i < 6; ++i) {
                const auto& item = (*bus)[i];
                valid = valid && item && item->Type == EJson::Number && item->TryGetNumber(v[i]) &&
                        FMath::IsFinite(v[i]);
            }
            const auto id = [](double n) {
                return n >= -1 && n < nl::busui::count && n == std::floor(n);
            };
            if (valid && id(v[1]) && id(v[4]) && (v[2] == 0.0 || v[2] == 1.0) && (v[3] == 0.0 || v[3] == 1.0) &&
                Mode.Line.restore({v[0], int(v[1]), bool(v[2]), bool(v[3]), int(v[4]), v[5]})) {
                if (Mode.bRide || Mode.School.active() || Mode.Record.pending() || Mode.Sim->driving >= 0 ||
                    Mode.StationPath >= 0 || Mode.Sim->metro.inside() || Mode.Sim->inWater ||
                    Mode.Bikes.returning(*Mode.Sim) || Mode.Bikes.toss.active())
                    Mode.CancelBus();
                else if (Mode.Line.state.aboard) {
                    Mode.Sim->player = Mode.Line.seat();
                    Mode.Sim->onFloor = true;
                    Mode.Sim->walking = {};
                    Mode.Sim->motion = Mode.Sim->lift = 0.0;
                    Mode.bAutoExit = false;
                    Mode.Route.clear();
                    Mode.RouteLength = 0.0;
                    Mode.RouteMode = -1;
                } else if (Mode.Line.state.waiting >= 0 &&
                           Mode.Line.nearStop(Mode.Sim->player) != Mode.Line.state.waiting)
                    Mode.Line.cancel();
            }
        }
    }

    void Apply(ANingliuMode& Mode, nl::DamageField&& stagedDamage) {
        Mode.BreakView.Clear(Mode);
        Mode.Damage = MoveTemp(stagedDamage);
        Mode.City.damage = &Mode.Damage;
        Mode.RepairIndex = 0;
        Mode.Scene.StopBreakSounds();
        Mode.Scene.StopFieldSounds();
        Mode.Bump.reset();
        // 老存档的 Stopped 已计入处分，继续原问询，不能另开一次追击。
        RestoreRecords(Mode);
        RestoreStudent(Mode);
        Mode.Sim = MoveTemp(Restored);
        Mode.Bikes = std::move(Fleet);
        Mode.Train = MakeUnique<nl::S8>(Mode.City);
        auto Player = ReadPose(**PlayerData);
        Mode.Sim->place(Player.p, Player.ang, Player.h);
        RestoreVehicles(Mode);
        RestorePlayer(Mode, Player);
        const bool movedBus = Mode.Sim->normalizeShuttles();
        const int movedBikes = Mode.Bikes.normalizeCampus(*Mode.Sim);

        RestorePatrol(Mode);
        RestoreClock(Mode);
        RestoreTrain(Mode);
        RestorePass(Mode);
        RestoreView(Mode);
        RestoreRoute(Mode);
        RestoreJournal(Mode);
        RestoreIssue(Mode);
        RestoreTrackersAndBag(Mode);
        RestoreBus(Mode);
        Mode.WeatherClass.close();
        Mode.Scene.Quality(Mode.Quality);
        Mode.ApplyLook();
        Mode.Life->reset();
        Mode.Roadside.clear();
        Mode.ToastTime = 0.0;
        Mode.Kit = {};
        Mode.Flight = {};
        Mode.bCarry = true;
        Mode.bSandbox = false;
        Mode.bGameStarted = true;
        Mode.bPausedStory = false;
        Mode.LastSave = Mode.Seconds;
        Mode.BreakView.Sync(Mode, 0.0, true);
        Mode.Open(ENLPage::Play);
        if (movedBikes > 0)
            Mode.Note(TEXT("原存档中停在校外的电动车已移回校内，按 K 查看位置。"), 5.0);
        else if (movedBus)
            Mode.Note(TEXT("原存档的小公交已返回校内停靠点。"), 5.0);
    }
};
} // namespace

bool ANingliuMode::LoadText(const FString& Text, bool bValidateOnly) {
    TSharedPtr<FJsonObject> Root;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid())
        return false;

    FJourneyReader candidate(Root);
    if (!candidate.ReadHeader())
        return false;

    // Build defaults, parking tests and all later position checks against
    // the candidate geometry. Any early return restores the live pointer.
    nl::DamageField stagedDamage;
    stagedDamage.allowWall = [this](const nl::BreakSite& site) {
        return BreakView.Possible(site);
    };
    if (!nl::break_save::Read(*Root, City, stagedDamage))
        return false;
    nl::break_save::Binding previewDamage(City, stagedDamage);

    if (!candidate.ReadFleet(City) || !candidate.CheckRide() || !candidate.ReadBuilding() ||
        !candidate.ReadConduct())
        return false;
    // All checks above build an isolated candidate. Never touch the live
    // character, UI or mode when inspecting a potential replacement backup.
    if (bValidateOnly)
        return true;
    previewDamage.restore();

    candidate.Apply(*this, MoveTemp(stagedDamage));
    return true;
}
