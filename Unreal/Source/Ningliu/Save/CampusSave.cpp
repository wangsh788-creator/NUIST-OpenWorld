#include "NingliuMode.h"
#include "BankReturn.h"
#include "MingdeReturn.h"
#include "JourneyBag.inl"
#include "JourneyLearning.inl"
#include "JourneyContacts.inl"
#include "JourneyField.inl"
#include "JourneyBreaks.inl"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Guid.h"
#include "HAL/FileManager.h"

namespace {
constexpr auto Current = TEXT("Arrival.json");
constexpr auto Backup = TEXT("BeforeSandbox.json");
constexpr auto LastGood = TEXT("LastGood.json");
constexpr auto PreviousJourney = TEXT("PreviousJourney.json");

bool SafeWrite(const FString& Path, const FString& Value) {
    if (Path.IsEmpty() || Value.IsEmpty())
        return false;
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
    FString Tmp = Path + TEXT(".tmp");
    if (!FFileHelper::SaveStringToFile(Value, *Tmp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        return false;
    return IFileManager::Get().Move(*Path, *Tmp, true, false, false, true);
}

bool CommitJourney(const FString& Dir, const FString& Data) {
    if (Dir.IsEmpty() || !SafeWrite(Dir / Current, Data))
        return false;
    // Keep the same successful frame independently of sandbox and new-game
    // snapshots, which can refer to an older journey. A failed secondary
    // write leaves the committed primary slot readable.
    if (!SafeWrite(Dir / LastGood, Data))
        UE_LOG(LogTemp, Warning, TEXT("N219 could not update the recovery copy"));
    return true;
}

TSharedPtr<FJsonObject> WritePose(nl::Pose P) {
    auto Obj = MakeShared<FJsonObject>();
    Obj->SetNumberField(TEXT("x"), P.p.x);
    Obj->SetNumberField(TEXT("z"), P.p.z);
    Obj->SetNumberField(TEXT("height"), P.h);
    Obj->SetNumberField(TEXT("bearing"), P.ang);
    return Obj;
}

nl::Pose ReadPose(const FJsonObject& Obj) {
    return {{nl::clamp(Obj.GetNumberField(TEXT("x")), -6200, 2600),
             nl::clamp(Obj.GetNumberField(TEXT("z")), -3800, 4800)},
            nl::clamp(Obj.GetNumberField(TEXT("height")), -9, 90),
            nl::turn(Obj.GetNumberField(TEXT("bearing")))};
}
}

FString ANingliuMode::SaveText() const {
    auto Root = MakeShared<FJsonObject>();
    auto Num = [&](const TCHAR* Key, double Value) {
        Root->SetNumberField(Key, Value);
    };
    Num(TEXT("waterfrontRevision"), 1);
    Num(TEXT("mingdeShopRevision"), 1);
    Num(TEXT("version"), 3);
    Root->SetStringField(TEXT("name"), Person.Name);
    if (!bSandbox && !nl::break_save::Write(*Root, Damage))
        return {};
    if (!bSandbox && Track.best > 0.0)
        Num(TEXT("ovalPB"), Track.best);
    if (!bSandbox) {
        const auto& stats = Sports.records;
        if (stats.penalty[0])
            Num(TEXT("fengPenalties"), stats.penalty[0]);
        if (stats.penalty[1])
            Num(TEXT("mainPenalties"), stats.penalty[1]);
        if (stats.weave[0] > 0.0)
            Num(TEXT("fengDrillPB"), stats.weave[0]);
        if (stats.weave[1] > 0.0)
            Num(TEXT("mainDrillPB"), stats.weave[1]);
        if (stats.sprint > 0.0)
            Num(TEXT("fengSprintPB"), stats.sprint);
    }
    if (!bSandbox && Record.count()) {
        Num(TEXT("conduct"), int(Record.stage));
        Num(TEXT("citations"), Record.school);
        Num(TEXT("visits"), Record.visits);
        Num(TEXT("involved"), int(Record.whom));
        Num(TEXT("meetingTime"), Record.when);
        Num(TEXT("meetingPolice"), Record.police ? 1 : 0);
        Num(TEXT("meetingX"), Record.local.x);
        Num(TEXT("meetingZ"), Record.local.z);
        Num(TEXT("meetingYaw"), Record.yaw);
        const auto* a = Response.last();
        if (a && !Record.inside()) {
            Num(TEXT("sceneX"), a->site.p.x);
            Num(TEXT("sceneZ"), a->site.p.z);
            Num(TEXT("sceneH"), a->site.h);
            Num(TEXT("sceneAge"), a->age);
            Num(TEXT("sceneAngle"), (a->path.front().p - Sim->player.p).yaw());
        }
    }
    Root->SetStringField(TEXT("bikeFleet"), FString(UTF8_TO_TCHAR(Bikes.encode().c_str())));
    Num(TEXT("weather"), Weather);
    Num(TEXT("weatherMode"), WeatherMode);
    Num(TEXT("zoom"), Zoom);
    Num(TEXT("camera"), CameraStyle);
    Num(TEXT("lights"), bLights ? 1 : 0);
    Num(TEXT("railPan"), RailPan);
    Num(TEXT("railPitch"), RailPitch);
    Num(TEXT("rideElapsed"), WorldTime - RailStartWorld);
    if (bRide)
        Num(TEXT("railManual"), bRailManual ? 1 : 0);
    Num(TEXT("trackedBike"), TrackedBike);
    if (bReturnLater && Bikes.onQuest())
        Num(TEXT("recoveryLater"), 1);
    if (Pin.IsSet && Pin.ParkingPost >= 0 && AfterParking.IsSet) {
        Root->SetStringField(TEXT("walkPinName"), AfterParking.Label);
        Root->SetObjectField(TEXT("walkPin"), WritePose({AfterParking.Location, AfterParking.Height, 0}));
    }
    if (Pin.IsSet) {
        if (Pin.ParkingPost >= 0)
            Root->SetNumberField(TEXT("parkingPost"), nl::City::savedPost(Pin.ParkingPost));
        Root->SetStringField(TEXT("pinName"), Pin.Label);
        Root->SetObjectField(TEXT("pin"), WritePose({Pin.Location, Pin.Height, 0}));
    }
    Num(TEXT("gender"), Person.Gender);
    Num(TEXT("jacket"), Person.Jacket);
    Num(TEXT("pants"), Person.Pants);
    Num(TEXT("bag"), Person.Bag);
    Num(TEXT("hair"), Person.Hair);
    Num(TEXT("glasses"), Person.Glasses ? 1 : 0);
    Num(TEXT("college"), Person.College);
    Num(TEXT("time"), Sim->skytime);
    Num(TEXT("quest"), QuestStep);
    Num(TEXT("gate"), PassedGate);
    Num(TEXT("photoCount"), PhotoCount);
    Num(TEXT("angle"), ViewYaw);
    Num(TEXT("pitch"), ViewPitch);
    Num(TEXT("first"), bFirst ? 1 : 0);
    Num(TEXT("step"), OnRoute);
    Num(TEXT("stationPath"), StationPath);
    Num(TEXT("driving"), Sim->driving);
    const auto& pass = Sim->metro;
    Num(TEXT("fareBalance"), pass.balance);
    Num(TEXT("fareArrears"), pass.arrears);
    Num(TEXT("fareAdjustments"), pass.adjustments);
    Num(TEXT("fareOrigin"), pass.origin);
    Num(TEXT("fareSite"), pass.site);
    Num(TEXT("journeys"), pass.journeys);
    Num(TEXT("lastOrigin"), pass.lastOrigin);
    Num(TEXT("lastExit"), pass.lastExit);
    Num(TEXT("fareBank"), pass.bank);
    Num(TEXT("fareLane"), pass.lane);
    Num(TEXT("fareDir"), pass.dir);
    Num(TEXT("farePhase"), int(pass.phase));
    Num(TEXT("fareTime"), pass.time);
    Num(TEXT("fareSlide"), pass.slide);
    Num(TEXT("fareCrossed"), pass.crossed ? 1 : 0);
    Num(TEXT("escort"), nl::City::savedPost(Sim->escort));
    Num(TEXT("escortSide"), Sim->escortSide);
    Num(TEXT("watchClock"), Sim->duty);
    Num(TEXT("watchAlert"), nl::City::savedPost(Sim->alerted));
    Num(TEXT("watchCooldown"), Sim->attention);
    Num(TEXT("quietTime"), Sim->slipping ? Sim->rushLeft : 0.0);
    if (Bikes.wallRoute && Bikes.stage == 2)
        Root->SetObjectField(TEXT("wallGoal"), WritePose(Bikes.wallGoal));
    Num(TEXT("walked"), Sim->metres);
    Num(TEXT("driven"), Sim->driven);
    const bool betweenSupports = Sim->traversal.active() || Sim->traversal.armed;
    const auto supported = betweenSupports   ? Sim->traversal.safePose()
                           : School.active() ? Sim->player
                                             : Sim->getSafeSavePose();
    Num(TEXT("walkX"), betweenSupports ? 0.0 : Sim->walking.x);
    Num(TEXT("walkZ"), betweenSupports ? 0.0 : Sim->walking.z);
    Num(TEXT("lift"), betweenSupports ? 0.0 : Sim->lift);
    Num(TEXT("stride"), Sim->cadence);
    Num(TEXT("motion"), betweenSupports ? 0.0 : Sim->motion);
    Num(TEXT("grounded"), betweenSupports || Sim->onFloor ? 1 : 0);
    Num(TEXT("guide"), bGuide ? 1 : 0);
    Num(TEXT("volume"), SoundVolume);
    Num(TEXT("music"), bMusic ? 1 : 0);
    Num(TEXT("quality"), Quality);
    Num(TEXT("worldTime"), WorldTime);
    Num(TEXT("ride"), bRide ? 1 : 0);
    Num(TEXT("stop"), Train->target);
    Num(TEXT("direction"), Train->direction);
    Num(TEXT("phase"), int(Train->phase));
    Num(TEXT("railTime"), Train->time);
    Num(TEXT("railDur"), Train->duration);
    Num(TEXT("railPosition"), Train->position);
    Num(TEXT("railDoor"), Train->door);
    Num(TEXT("railSpeed"), Train->speed);
    Num(TEXT("railStart"), Train->start);
    Num(TEXT("railEnd"), Train->end);
    // Optional, so pre-interior v2 and v3 journeys remain readable. Room
    // controls are stored even after walking back out of a building.
    if (School.card.title >= 0) {
        Num(TEXT("libraryTitle"), School.card.title);
        Num(TEXT("libraryPages"), School.card.pages);
        Num(TEXT("libraryRead"), School.card.finished);
    }
    if (School.library() && School.card.north)
        Num(TEXT("libraryNorth"), 1.0);
    if (School.mingde())
        Num(TEXT("mingdeLayout"), School.northMingde ? 2 : 1);
    if (School.active()) {
        Num(TEXT("schoolSite"), School.site);
        Num(TEXT("schoolFloor"), School.level);
        Num(TEXT("schoolSteps"), School.between);
        Num(TEXT("schoolSeat"), School.seat);
        const auto savedLocal = betweenSupports ? School.building().local(supported.p) : School.pos;
        Num(TEXT("schoolX"), savedLocal.x);
        Num(TEXT("schoolZ"), savedLocal.z);
        Num(TEXT("aisleX"), School.beforeSeat.x);
        Num(TEXT("aisleZ"), School.beforeSeat.z);
        Num(TEXT("roomGoal"), GuidedRoom);
    }
    FString switches;
    for (const auto& v : School.states)
        switches.AppendChar(TCHAR('0' + v.slide + 1 + (v.dim ? 5 : 0)));
    while (!switches.IsEmpty() && switches[switches.Len() - 1] == TCHAR('0'))
        switches.LeftChopInline(1, EAllowShrinking::No);
    if (!switches.IsEmpty())
        Root->SetStringField(TEXT("roomControls"), switches);
    Root->SetObjectField(TEXT("player"), WritePose(supported));
    TArray<TSharedPtr<FJsonValue>> Vehicles;
    for (const auto& Car : Sim->cars) {
        auto Obj = WritePose(Car.pose);
        Obj->SetObjectField(TEXT("home"), WritePose(Car.home));
        Obj->SetNumberField(TEXT("speed"), Car.speed);
        Obj->SetNumberField(TEXT("slide"), Car.slide);
        Obj->SetNumberField(TEXT("spin"), Car.spin);
        Obj->SetNumberField(TEXT("vert"), Car.vert);
        Obj->SetNumberField(TEXT("pitch"), Car.pitch);
        Obj->SetNumberField(TEXT("roll"), Car.roll);
        Obj->SetNumberField(TEXT("steer"), Car.steer);
        Obj->SetNumberField(TEXT("steerYaw"), Car.steerYaw);
        Obj->SetBoolField(TEXT("brake"), Car.braking);
        Obj->SetBoolField(TEXT("air"), Car.air);
        Vehicles.Add(MakeShared<FJsonValueObject>(Obj));
    }
    Root->SetArrayField(TEXT("vehicles"), Vehicles);
    nl::bag_save::Write(*Root, Bag);
    if (Line.ready()) {
        const auto& s = Line.state;
        TArray<TSharedPtr<FJsonValue>> bus;
        for (double v :
             {s.phase, double(s.waiting), double(s.aboard), double(s.requested), double(s.exitStop), s.pace})
            bus.Add(MakeShared<FJsonValueNumber>(v));
        Root->SetArrayField(TEXT("eastLoop"), MoveTemp(bus));
    }
    nl::study_save::Write(*Root, Journal, WeatherLessons);
    nl::contact_save::Write(*Root, Contacts);
    nl::field_save::Write(*Root, FieldBook);
    if (QuestStep >= 3 && Edition.valid()) {
        TArray<TSharedPtr<FJsonValue>> row;
        for (const int n : Edition.save())
            row.Add(MakeShared<FJsonValueNumber>(n));
        Root->SetArrayField(TEXT("firstIssue"), MoveTemp(row));
        if (!IssuePhoto.IsEmpty())
            Root->SetStringField(TEXT("issuePhoto"), IssuePhoto);
    }
    if (School.social()) {
        Num(TEXT("commonLights"), School.commonRoom.dim ? 1 : 0);
        if (nl::commons::kitchen(School.site))
            Num(TEXT("tray"), Tray);
    }
    FString Text;
    FJsonSerializer::Serialize(Root, TJsonWriterFactory<>::Create(&Text));
    return Text;
}

bool ANingliuMode::LoadText(const FString& Text, bool bValidateOnly) {
    TSharedPtr<FJsonObject> Root;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid())
        return false;
    auto Num = [&](const TCHAR* Key, double Def = 0.0) {
        double V = 0.0;
        return Root->TryGetNumberField(Key, V) && FMath::IsFinite(V) ? V : Def;
    };
    auto Id = [&](const TCHAR* Key, int Max, int Min = 0) {
        return int(nl::clamp(Num(Key), Min, Max));
    };
    const TSharedPtr<FJsonObject>* P = nullptr;
    const TArray<TSharedPtr<FJsonValue>>* Vehicles = nullptr;
    const double Version = Num(TEXT("version"));
    if ((Version != 2 && Version != 3) || !Root->TryGetObjectField(TEXT("player"), P) || !P || !P->IsValid() ||
        !Root->TryGetArrayField(TEXT("vehicles"), Vehicles) || !Vehicles)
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
    auto Restored = MakeUnique<nl::Run>(City);
    nl::BikeFleet Fleet;
    Fleet.init(*Restored);
    if (Vehicles->Num() != (Version == 2 ? 10 : int(Restored->cars.size())))
        return false;
    Restored->driving = Id(TEXT("driving"), Vehicles->Num() - 1, -1);
    if (Version == 3) {
        FString Data;
        if (!Root->TryGetStringField(TEXT("bikeFleet"), Data) || !Fleet.decode(TCHAR_TO_UTF8(*Data), *Restored))
            return false;
    } else if (Fleet.valid(Restored->driving) && Restored->driving != nl::BikeFleet::own)
        Fleet.scanned = Restored->driving;
    const auto ValidPose = [](const TSharedPtr<FJsonObject>& Obj) {
        if (!Obj)
            return false;
        for (const TCHAR* Key : {TEXT("x"), TEXT("z"), TEXT("height"), TEXT("bearing")}) {
            double V = 0;
            if (!Obj->TryGetNumberField(Key, V) || !FMath::IsFinite(V))
                return false;
        }
        return true;
    };
    if (!ValidPose(*P))
        return false;
    for (const auto& Value : *Vehicles) {
        if (!Value || Value->Type != EJson::Object || !ValidPose(Value->AsObject()))
            return false;
    }
    FString SavedName;
    if (!Root->TryGetStringField(TEXT("name"), SavedName) || SavedName.TrimStartAndEnd().IsEmpty())
        return false;
    // Waiting has no automatic transition with a passenger aboard. A closed
    // door or a missing train there would permanently strand a resumed rider.
    const double ride = Num(TEXT("ride"));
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
    nl::TeachingPlan inside;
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
    int guide = -1;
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
        const auto saved = ReadPose(**P);
        const nl::V local{Num(TEXT("schoolX"), 999.0), Num(TEXT("schoolZ"), 999.0)};
        if ((wing.world(local) - saved.p).size2() > 0.0001)
            return false;
        if (inside.between >= 0 &&
            (inside.between + 1 >= wing.levels || (inside.between != floor && inside.between + 1 != floor) ||
             seat >= 0 || local.z <= inside.start || local.x >= inside.stairEnd()))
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
            if (!inside.restoreAisle(inside.pos) || !inside.sit(seat) || (inside.pos - local).size2() > 0.0001)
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
    nl::Conduct report;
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
    // All checks above build an isolated candidate. Never touch the live
    // character, UI or mode when inspecting a potential replacement backup.
    if (bValidateOnly)
        return true;
    previewDamage.restore();
    BreakView.Clear(*this);
    Damage = MoveTemp(stagedDamage);
    City.damage = &Damage;
    RepairIndex = 0;
    Scene.StopBreakSounds();
    Scene.StopFieldSounds();
    Bump.reset();
    Record = report;
    Response.clear();
    Track = {};
    Track.restoreBest(nl::clamp(Num(TEXT("ovalPB")), 0.0, 999999.0));
    Sports = {};
    SportKeys = {};
    Sports.records = nl::sports::Records::fromArchive(Num(TEXT("fengPenalties")), Num(TEXT("mainPenalties")),
                                                      Num(TEXT("fengDrillPB")), Num(TEXT("mainDrillPB")),
                                                      Num(TEXT("fengSprintPB")));
    Court.stop();
    Action.stop();
    Gesture = {};
    bCourtTap = bCourtHeld = false;
    School = std::move(inside);
    bTightCamera = bElevator = false;
    GuidedRoom = guide;
    Lessons.Dirty = true;
    Person.Name = SavedName.Left(12);
    Person.Gender = Id(TEXT("gender"), 1);
    Person.Hair = Id(TEXT("hair"), 3);
    Person.Jacket = Id(TEXT("jacket"), 7);
    Person.Bag = Id(TEXT("bag"), 5);
    Person.Pants = Id(TEXT("pants"), 3);
    Person.Glasses = Id(TEXT("glasses"), 1) != 0;
    Person.College = Id(TEXT("college"), 9);
    QuestStep = Id(TEXT("quest"), 3);
    PassedGate = Id(TEXT("gate"), 2);
    PhotoCount = Id(TEXT("photoCount"), 99999);
    Sim = MoveTemp(Restored);
    Bikes = std::move(Fleet);
    Train = MakeUnique<nl::S8>(City);
    auto Player = ReadPose(**P);
    Sim->place(Player.p, Player.ang, Player.h);
    for (int j = 0; j < Vehicles->Num() && j < (int)Sim->cars.size(); j++) {
        const auto& Value = (*Vehicles)[j];
        if (Value->Type != EJson::Object)
            continue;
        auto& Car = Sim->cars[j];
        Car.pose = ReadPose(*Value->AsObject());
        Car.sunk = City.ground(Car.pose.p, Car.pose.h).wet && Car.pose.h < -0.79;
        if (Version == 3) {
            const auto& Obj = Value->AsObject();
            const TSharedPtr<FJsonObject>* Base = nullptr;
            if (Obj->TryGetObjectField(TEXT("home"), Base) && Base && ValidPose(*Base))
                Car.home = ReadPose(**Base);
            auto Field = [&](const TCHAR* Key, double limit) {
                double V = 0;
                return Obj->TryGetNumberField(Key, V) && FMath::IsFinite(V) ? nl::clamp(V, -limit, limit) : 0.0;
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
    Sim->driving = Id(TEXT("driving"), int(Sim->cars.size()) - 1, -1);
    if (Sim->driving < 0) {
        Sim->walking = {nl::clamp(Num(TEXT("walkX")), -9, 9), nl::clamp(Num(TEXT("walkZ")), -9, 9)};
        Sim->lift = nl::clamp(Num(TEXT("lift")), -80, 6);
        Sim->cadence = nl::turn(Num(TEXT("stride")));
        Sim->motion = nl::clamp(Num(TEXT("motion")), 0, 9);
        Sim->onFloor = Num(TEXT("grounded"), Sim->onFloor ? 1 : 0) > 0.5;
        // place() snaps a newly teleported player to a nearby floor. Preserve
        // the exact first or last airborne frame when reading a journey.
        if (!Sim->onFloor && Player.h > Sim->player.h)
            Sim->player.h = Player.h;
    }
    if (School.active())
        School.sync(*Sim);
    else if (Num(TEXT("waterfrontRevision")) < 1.0 && ride == 0.0 && Sim->driving < 0 && Sim->onFloor &&
             !Sim->inWater) {
        auto shoulder = Sim->player;
        if (nl::bankReturn(City, shoulder))
            Sim->place(shoulder.p, shoulder.ang, shoulder.h);
    }
    if (Num(TEXT("waterfrontRevision")) < 1.0) {
        for (int j = 0; j < int(Sim->cars.size()); ++j)
            nl::bankVehicle(*Sim, j);
    }
    if (Num(TEXT("mingdeShopRevision")) < 1.0)
        nl::restoreMingdeStreet(*Sim, !School.active() && ride == 0.0);
    bool movedBus = Sim->normalizeShuttles();
    const int movedBikes = Bikes.normalizeCampus(*Sim);
    Sim->duty = nl::clamp(Num(TEXT("watchClock")), 0.0, 86400.0);
    Sim->alerted = nl::City::currentPost(Num(TEXT("watchAlert"), -1.0));
    Sim->attention = nl::clamp(Num(TEXT("watchCooldown")), 0.0, 1.65);
    const TSharedPtr<FJsonObject>* wall = nullptr;
    if (Bikes.stage == 2 && Root->TryGetObjectField(TEXT("wallGoal"), wall) && wall && ValidPose(*wall)) {
        const auto dst = ReadPose(**wall);
        if (City.nearFence(dst.p, 2.8, dst.h) && !City.inCampusAt(dst.p, dst.h) &&
            !City.blocked(dst.p, dst.h, 0.38, 1.8)) {
            Bikes.wallGoal = dst;
            Bikes.wallRoute = true;
        }
    }
    const int escort = nl::City::currentPost(Num(TEXT("escort"), -1.0));
    const int side = Id(TEXT("escortSide"), 1, -1);
    if (escort >= 0 && side && Sim->driving == nl::BikeFleet::own) {
        const auto& g = City.guards[escort];
        if (g.nearby(Sim->focus().p, 8.2) &&
            ((g.internal() && Bikes.stage != 2 && g.depth(Sim->focus().p) * side >= -2.95) ||
             (!g.internal() && Bikes.stage == 2 && side == 1))) {
            Sim->escort = escort;
            Sim->escortSide = side;
            if (!g.internal() && Bikes.stage == 2 && Num(TEXT("quietTime")) > 0.0) {
                Sim->slipping = true;
                Sim->rushLeft = nl::clamp(Num(TEXT("quietTime")), 0.01, 7.2);
            }
        }
    }
    if (Sim->driving >= 0)
        Sim->inWater = Sim->cars[Sim->driving].sunk;
    Sim->skytime = nl::clamp(Num(TEXT("time"), 992), 0.0, 1439.999);
    Sim->metres = Num(TEXT("walked"));
    Sim->driven = Num(TEXT("driven"));
    WorldTime = Num(TEXT("worldTime"));
    bFirst = Id(TEXT("first"), 1) != 0;
    Scene.SyncRail(false, false);
    Foot.reset();
    AnnouncementTime = 0.0;
    Train->announcement = 0;
    bRide = Id(TEXT("ride"), 1) != 0;
    Train->target = Id(TEXT("stop"), 1);
    Train->direction = Num(TEXT("direction")) < 0 ? -1 : 1;
    Train->phase = nl::S8::Phase(Id(TEXT("phase"), 5));
    Train->position = Num(TEXT("railPosition"));
    Train->time = Num(TEXT("railTime"));
    Train->duration = std::max(0.05, Num(TEXT("railDur"), 24));
    Train->speed = Num(TEXT("railSpeed"));
    Train->door = Num(TEXT("railDoor"));
    Train->start = Num(TEXT("railStart"));
    Train->end = Num(TEXT("railEnd"));
    StationPath = Id(TEXT("stationPath"), 3, -1);
    OnRoute = Id(TEXT("step"), 64);
    // An old save may predate tap-in. Reconstruct its side of the gates
    // from the avatar's elevation and position, never from the next waypoint.
    auto& pass = Sim->metro;
    const int zone = bRide || Sim->driving >= 0 ? -1 : City.paidSite(Sim->player);
    const bool active = bRide || zone >= 0;
    const int from = active ? int(nl::clamp(Num(TEXT("fareOrigin"), 2.0), 0.0, 2.0)) : -1;
    pass.board(from);
    pass.site = zone;
    pass.balance = int(nl::clamp(Num(TEXT("fareBalance"), nl::MetroPass::credit), 0.0, nl::MetroPass::ceiling));
    pass.arrears = Id(TEXT("fareArrears"), 1999998);
    pass.adjustments = Id(TEXT("fareAdjustments"), 999999);
    pass.settle();
    if (Root->HasField(TEXT("fareOrigin"))) {
        pass.journeys = Id(TEXT("journeys"), 999999);
        pass.lastOrigin = Id(TEXT("lastOrigin"), 2, -1);
        pass.lastExit = Id(TEXT("lastExit"), 1, -1);
        if (!bRide && Sim->driving < 0) {
            pass.bank = Id(TEXT("fareBank"), int(City.gates.size()) - 1, -1);
            pass.lane = Id(TEXT("fareLane"), 1, -1);
            pass.dir = Id(TEXT("fareDir"), 1, -1);
            pass.phase = nl::MetroPass::State(Id(TEXT("farePhase"), int(nl::MetroPass::Closing)));
            pass.time = Num(TEXT("fareTime"));
            pass.slide = Num(TEXT("fareSlide"));
            pass.crossed = Id(TEXT("fareCrossed"), 1) > 0;
            if (!pass.validFor(City, Sim->player))
                pass.shut();
        }
    }
    bGuide = Num(TEXT("guide"), 1.0) > 0.5;
    SoundVolume = nl::clamp(Num(TEXT("volume"), 0.73), 0.0, 1.0);
    bMusic = Id(TEXT("music"), 1) != 0;
    Quality = Id(TEXT("quality"), 2);
    ViewYaw = Num(TEXT("angle"));
    ViewPitch = Num(TEXT("pitch"));
    ViewIdle = 0;
    ClearPin();
    Goal = {};
    WeatherMode = 0;
    if (Record.pending() && !Record.inside()) {
        const auto& p = Sim->player;
        const double at = nl::turn(Num(TEXT("sceneAngle"), ViewYaw));
        nl::Pose q = {{Num(TEXT("sceneX"), p.p.x), Num(TEXT("sceneZ"), p.p.z)}, Num(TEXT("sceneH"), p.h), 0.0};
        if ((q.p - p.p).size2() > 6.25 || std::abs(q.h - p.h) > 1.4 || (q.p - p.p).size2() < 0.01)
            q = {p.p + nl::front(ViewYaw) * 0.96, p.h, 0.0};
        Response.attend(*Sim, School, Action, {Record.whom, 0, q}, Record.police, at);
        if (!Response.calls.empty())
            Response.calls.back().sample(nl::clamp(Num(TEXT("sceneAge")), 0.0, 7.1));
    }
    bReturnLater = Bikes.onQuest() && Sim->driving != nl::BikeFleet::own && Id(TEXT("recoveryLater"), 1) > 0;
    bAutoExit = false;
    AutoLastIndex = RouteMode = TrackedBike = ScanId = -1;
    ScanEnd = 0;
    Route.clear();
    bPhotoDelay = false;
    Zoom = nl::clamp(Num(TEXT("zoom"), 1), 0.61, 2.3);
    CameraStyle = Id(TEXT("camera"), 2);
    Weather = TargetWeather = nl::clamp(Num(TEXT("weather")), 0, 1);
    WeatherMode = Id(TEXT("weatherMode"), 3);
    bLights = Id(TEXT("lights"), 1) != 0;
    RailPan = nl::turn(Num(TEXT("railPan")));
    RailPitch = nl::clamp(Num(TEXT("railPitch"), 0.04), -1.22, 1.21);
    RailStartWorld = WorldTime - nl::clamp(Num(TEXT("rideElapsed"), Train->time), 0.0, 1.0e8);
    // Old saves used the pan angle as a proxy for manual mode. Keep
    // their first frame and let the next real input take over smoothly.
    const bool wasManual = CameraStyle != 0 || std::abs(RailPan) >= 0.05;
    bRailManual = bRide && Num(TEXT("railManual"), wasManual ? 1.0 : 0.0) >= 0.5;
    FString Label;
    const TSharedPtr<FJsonObject>* Mark = nullptr;
    if (Root->TryGetStringField(TEXT("pinName"), Label) && Root->TryGetObjectField(TEXT("pin"), Mark) && Mark &&
        ValidPose(*Mark)) {
        auto pose = ReadPose(**Mark);
        Pin = {pose.p, Label.Left(32), pose.h, true};
        if (Pin.Label == TEXT("中苑操场") && (pose.p - nl::feng::origin).len() < 25.0)
            Pin = {nl::feng::entrance().p, TEXT("风云赛场"), nl::feng::entrance().h, true};
        if (Pin.Label == TEXT("自选地点") && (pose.p - nl::V{-2514.70843, 644.74058}).size2() < 144.0)
            Pin.Label = TEXT("中苑主田径场");
        // A named bay follows its post when roads are rebuilt. Ordinary map
        // pins, including older ones with no parkingPost, keep their position.
        const int post = nl::City::currentPost(Num(TEXT("parkingPost"), -1.0));
        if (post >= 0 && post < int(City.guards.size())) {
            const auto& guard = City.guards[post];
            if (!guard.internal())
                Pin = {guard.bay, Label.Left(32), City.ground(guard.bay).h, true, post};
        }
        if (Pin.ParkingPost < 0)
            TrackedBike = Id(TEXT("trackedBike"), int(Sim->cars.size()) - 1, -1);
        else if (Root->TryGetStringField(TEXT("walkPinName"), Label) &&
                 Root->TryGetObjectField(TEXT("walkPin"), Mark) && Mark && ValidPose(*Mark)) {
            const auto foot = ReadPose(**Mark);
            AfterParking = {foot.p, Label.Left(32), foot.h, true};
        }
    }
    JournalIndex = 0;
    JournalAlert = -1;
    JournalUntil = 0.0;
    nl::study_save::Read(*Root, QuestStep >= 3, pass.journeys, Journal, WeatherLessons);
    nl::contact_save::Read(*Root, Contacts);
    ResetContactUI();
    nl::field_save::Read(*Root, FieldBook);
    FieldUI.reset();
    IssuePhoto.Reset();
    PrintPhoto = nullptr;
    if (QuestStep >= 3)
        Root->TryGetStringField(TEXT("issuePhoto"), IssuePhoto);
    if (IssuePhoto.Len() > 100 || IssuePhoto != FPaths::GetCleanFilename(IssuePhoto) ||
        !IssuePhoto.StartsWith(TEXT("NUIST-")) || !IssuePhoto.EndsWith(TEXT("-group.png")) ||
        IssuePhoto.Contains(TEXT(":")) || IssuePhoto.Contains(TEXT("..")))
        IssuePhoto.Reset();
    Edition = {};
    Tray = -1;
    StoryPanel = StoryCursor = HistoryPage = 0;
    bStoryMistake = false;
    const TArray<TSharedPtr<FJsonValue>>* issue = nullptr;
    if (QuestStep >= 3 && Root->TryGetArrayField(TEXT("firstIssue"), issue) && issue) {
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
            Edition.load(row);
    }
    if (School.social()) {
        School.commonRoom.dim = Num(TEXT("commonLights")) == 1.0;
        if (nl::commons::kitchen(School.site))
            Tray = int(nl::clamp(Num(TEXT("tray"), -1.0), -1.0, 2.0));
        if (School.site == nl::commons::dining && Edition.beat == nl::story::Beat::Table)
            Tray = Edition.meal;
    }
    if (Contacts.tracked() >= 0 && FieldBook.tracked() >= 0)
        FieldBook.track(-1);
    nl::bag_save::Read(*Root, Bag);
    BagUI.reset();
    Line.restore({});
    BusUI = {};
    BusRelief.reset();
    const TArray<TSharedPtr<FJsonValue>>* bus = nullptr;
    if (Line.ready() && Root->TryGetArrayField(TEXT("eastLoop"), bus) && bus && bus->Num() == 6) {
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
            Line.restore({v[0], int(v[1]), bool(v[2]), bool(v[3]), int(v[4]), v[5]})) {
            if (bRide || School.active() || Record.pending() || Sim->driving >= 0 || StationPath >= 0 ||
                pass.inside() || Sim->inWater || Bikes.returning(*Sim) || Bikes.toss.active())
                CancelBus();
            else if (Line.state.aboard) {
                Sim->player = Line.seat();
                Sim->onFloor = true;
                Sim->walking = {};
                Sim->motion = Sim->lift = 0.0;
                bAutoExit = false;
                Route.clear();
                RouteLength = 0.0;
                RouteMode = -1;
            } else if (Line.state.waiting >= 0 && Line.nearStop(Sim->player) != Line.state.waiting)
                Line.cancel();
        }
    }
    WeatherClass.close();
    Scene.Quality(Quality);
    ApplyLook();
    Life->reset();
    Roadside.clear();
    ToastTime = 0.0;
    Flight = {};
    bCarry = true;
    bSandbox = false;
    bGameStarted = true;
    bPausedStory = false;
    LastSave = Seconds;
    BreakView.Sync(*this, 0.0, true);
    Open(ENLPage::Play);
    if (movedBikes > 0)
        Note(TEXT("原存档中停在校外的电动车已移回校内，按 K 查看位置。"), 5.0);
    else if (movedBus)
        Note(TEXT("原存档的小公交已返回校内停靠点。"), 5.0);
    return true;
}

FString ANingliuMode::SaveDirectory() const {
    // A verification run may only use the newly generated test directory.
    if (bTest)
        return VerificationSlots;
    return FPaths::ProjectSavedDir() / TEXT("SaveGames");
}

bool ANingliuMode::HasSavedJourney() const {
    const FString dir = SaveDirectory();
    if (dir.IsEmpty())
        return false;
    return FPaths::FileExists(dir / Current) || FPaths::FileExists(dir / LastGood) ||
           FPaths::FileExists(dir / Backup) || FPaths::FileExists(dir / PreviousJourney);
}

void ANingliuMode::BeginJourney(bool bReplace) {
    if (Page != ENLPage::Profile || !Sim)
        return;
    const FString dir = SaveDirectory();
    if (bHasSave && !bReplace) {
        bConfirmJourney = true;
        PageChoice = nl::ui::CancelRestart;
        Clicks.Reset();
        KeyDelay = 0.25;
        ConfirmMessage.Reset();
        return;
    }
    if (bReplace && !dir.IsEmpty()) {
        // Preserve the first playable journey, using exactly the resume
        // validator. A damaged primary must never displace a good fallback.
        FString data;
        bool allUnreadable = false;
        for (const TCHAR* name : {Current, LastGood, Backup, PreviousJourney}) {
            const FString candidate = dir / name;
            if (!FPaths::FileExists(candidate))
                continue;
            allUnreadable = true;
            FString probe;
            if (!FFileHelper::LoadFileToString(probe, *candidate) || !LoadText(probe, true))
                continue;
            if (FCString::Strcmp(name, PreviousJourney) != 0)
                data = MoveTemp(probe);
            allUnreadable = false;
            break;
        }
        bool ok = data.IsEmpty() || SafeWrite(dir / PreviousJourney, data);
        if (allUnreadable) {
            // No recognised version was readable. Keep byte-for-byte originals,
            // including data from a possible newer version, before replacement.
            const FString recovered =
                dir / (TEXT("Unrecognized-") + FGuid::NewGuid().ToString(EGuidFormats::Digits));
            auto& fs = IFileManager::Get();
            ok = fs.MakeDirectory(*recovered, true);
            for (const TCHAR* name : {Current, LastGood, Backup, PreviousJourney}) {
                const FString slot = dir / name;
                if (!ok || !fs.FileExists(*slot))
                    continue;
                ok = fs.Copy(*(recovered / name), *slot, false) == COPY_OK;
            }
        }
        if (!ok) {
            ConfirmMessage = TEXT("备份未成功，请检查磁盘空间。原存档已保留。");
            return;
        }
    }
    bGameStarted = false;
    Start(false);
    if (!Save(false) && !bTest)
        Note(TEXT("旅程暂时无法保存。请检查本机目录和磁盘空间。"), 6.0);
}

bool ANingliuMode::Save(bool bFeedback) {
    const FString dir = SaveDirectory();
    if (dir.IsEmpty() || !bReady || !bGameStarted || !Sim)
        return false;
    if (bSandbox) {
        if (bFeedback)
            Note(TEXT("自由漫游不会写入主线存档。"));
        return false;
    }
    // Validate exactly what will reach both slots before replacing either one.
    const FString candidate = SaveText();
    if (!LoadText(candidate, true)) {
        LastSave = Seconds;
        Note(TEXT("当前进度暂时无法保存，原存档已保留。请换个位置后按 F6 重试。"), 4.0);
        return false;
    }
    const bool ok = CommitJourney(dir, candidate);
    bHasSave |= ok;
    LastSave = Seconds;
    if (bFeedback)
        Note(ok ? TEXT("旅程已保存。") : TEXT("存档写入失败，请检查磁盘空间。"));
    return ok;
}

bool ANingliuMode::Resume() {
    const FString dir = SaveDirectory();
    if (dir.IsEmpty())
        return false;
    FString Data;
    if (FFileHelper::LoadFileToString(Data, *(dir / Current)) && LoadText(Data)) {
        if (!Toast.Contains(TEXT("返回校内")) && !Toast.Contains(TEXT("移回校内")))
            Note(TEXT("欢迎回来，") + Person.Name + TEXT("。"));
        return true;
    }
    if (FFileHelper::LoadFileToString(Data, *(dir / LastGood)) && LoadText(Data)) {
        Note(TEXT("已从最近一次保存的副本恢复进度。"));
        return true;
    }
    if (FFileHelper::LoadFileToString(Data, *(dir / Backup)) && LoadText(Data)) {
        Note(TEXT("已读取进入自由漫游之前的备份。"));
        return true;
    }
    if (FFileHelper::LoadFileToString(Data, *(dir / PreviousJourney)) && LoadText(Data)) {
        Note(TEXT("已从上一段旅程的备份恢复。"));
        return true;
    }
    Note(TEXT("没有可读取的存档。"));
    return false;
}

void ANingliuMode::Sandbox() {
    if (!bGameStarted || !Sim)
        return;
    if (!bSandbox) {
        FString candidate = SaveText();
        if (!LoadText(candidate, true)) {
            Note(TEXT("无法备份当前进度，已留在主线。请换个位置后按 F5 重试。"), 4.0);
            return;
        }
        StoryBackup = MoveTemp(candidate);
        const FString dir = SaveDirectory();
        bool saved = dir.IsEmpty();
        if (!dir.IsEmpty()) {
            const bool copy = SafeWrite(dir / Backup, StoryBackup);
            const bool active = CommitJourney(dir, StoryBackup);
            bHasSave |= copy || active;
            saved = copy && active;
            LastSave = Seconds;
        }
        EnableFreedom();
        Note(saved ? TEXT("自由漫游  ·  Q 漫游面板    Z 飞行    M 传送    F5 返回旅程")
                   : TEXT("已在内存保留当前旅程，磁盘备份未完整写入。"),
             6.1);
    } else {
        if (!StoryBackup.IsEmpty() && LoadText(StoryBackup)) {
            Note(TEXT("已恢复进入自由漫游前的旅程。"));
            return;
        }
        if (StoryBackup.IsEmpty() && !bHasSave) {
            LeaveSchool(false);
            Flight.reset();
            bSandbox = false;
            bGameStarted = false;
            Open(ENLPage::Profile);
            return;
        }
        if (!Resume()) {
            if (StoryBackup.IsEmpty()) {
                LeaveSchool(false);
                Flight.reset();
                bSandbox = false;
                bGameStarted = false;
                Open(ENLPage::Home);
                Note(TEXT("存档无法读取，可选新生报到。原文件仍保留。"), 7.0);
            } else {
                bSandbox = true;
                Note(TEXT("读取原进度失败，主线文件没有被改动。"));
            }
        }
    }
}

// The camera control belongs to the player, independent of story slots.
// In particular, returning from free play cannot undo an adjustment.
void ANingliuMode::ReadLookSetting() {
    // v1 stored a percentage of 0.00255 radians per mouse unit.
    // The new neutral point is exactly the v1 maximum. A legacy value
    // (including 300) must never be interpreted as another 3x multiplier.
    LookPercent = 100;
    const FString dir = bTest ? VerificationSlots : FPaths::ProjectSavedDir() / TEXT("Config");
    if (dir.IsEmpty())
        return;
    FString text;
    if (!FFileHelper::LoadFileToString(text, *(dir / TEXT("NingliuLook.txt"))))
        return;
    text.TrimStartAndEndInline();
    if (!text.RemoveFromStart(TEXT("v2/"), ESearchCase::CaseSensitive))
        return;
    const int value = FCString::Atoi(*text);
    if (value >= 50 && value <= 300 && value % 5 == 0 && text == FString::FromInt(value))
        LookPercent = value;
}

void ANingliuMode::AdjustLook(int Delta) {
    LookPercent = Delta ? FMath::Clamp(LookPercent + Delta, 50, 300) : 100;
    const FString dir = bTest ? VerificationSlots : FPaths::ProjectSavedDir() / TEXT("Config");
    if (!dir.IsEmpty() &&
        !SafeWrite(dir / TEXT("NingliuLook.txt"), TEXT("v2/") + FString::FromInt(LookPercent))) {
        Note(TEXT("本次已调整，暂时无法保存视角设置。"), 3.0);
        return;
    }
    Scene.Sound(TEXT("message"), 0.08 * SoundVolume);
}
