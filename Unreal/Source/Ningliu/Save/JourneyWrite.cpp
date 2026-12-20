#include "NingliuMode.h"
#include "JourneyBag.inl"
#include "JourneyLearning.inl"
#include "JourneyTerm.inl"
#include "JourneyContacts.inl"
#include "JourneyField.inl"
#include "JourneyBreaks.inl"
#include "JourneyPursuit.inl"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"

namespace {
TSharedPtr<FJsonObject> WritePose(nl::Pose P) {
    auto Obj = MakeShared<FJsonObject>();
    Obj->SetNumberField(TEXT("x"), P.p.x);
    Obj->SetNumberField(TEXT("z"), P.p.z);
    Obj->SetNumberField(TEXT("height"), P.h);
    Obj->SetNumberField(TEXT("bearing"), P.ang);
    return Obj;
}

// 数值、字符串和数组按原存档顺序落盘，旧的可选字段仍然只在有数据时写入。
struct FJourneyWriter {
    const ANingliuMode& Mode;
    const TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();

    void Num(const TCHAR* Key, double Value) { Root->SetNumberField(Key, Value); }

    void WriteRecords() {
        if (!Mode.bSandbox && Mode.Track.best > 0.0)
            Num(TEXT("ovalPB"), Mode.Track.best);
        if (!Mode.bSandbox) {
            const auto& stats = Mode.Sports.records;
            if (stats.penalty[0])
                Num(TEXT("fengPenalties"), stats.penalty[0]);
            if (stats.penalty[1])
                Num(TEXT("mainPenalties"), stats.penalty[1]);
            if (stats.weave[0] > 0.0)
                Num(TEXT("fengDrillPB"), stats.weave[0]);
            if (stats.weave[1] > 0.0)
                Num(TEXT("mainDrillPB"), stats.weave[1]);
            if (stats.penalty[2])
                Num(TEXT("eastPenalties"), stats.penalty[2]);
            if (stats.penalty[3])
                Num(TEXT("westPenalties"), stats.penalty[3]);
            if (stats.weave[2] > 0.0)
                Num(TEXT("eastDrillPB"), stats.weave[2]);
            if (stats.weave[3] > 0.0)
                Num(TEXT("westDrillPB"), stats.weave[3]);
            if (stats.sprint > 0.0)
                Num(TEXT("fengSprintPB"), stats.sprint);
        }
        if (!Mode.bSandbox && Mode.Record.count()) {
            Num(TEXT("conduct"), int(Mode.Record.stage));
            Num(TEXT("citations"), Mode.Record.school);
            Num(TEXT("visits"), Mode.Record.visits);
            Num(TEXT("involved"), int(Mode.Record.whom));
            Num(TEXT("meetingTime"), Mode.Record.when);
            Num(TEXT("meetingPolice"), Mode.Record.police ? 1 : 0);
            Num(TEXT("meetingX"), Mode.Record.local.x);
            Num(TEXT("meetingZ"), Mode.Record.local.z);
            Num(TEXT("meetingYaw"), Mode.Record.yaw);
        }
        if (!Mode.bSandbox && Mode.Response.current())
            nl::pursuit_save::Write(*Root, *Mode.Response.current());
    }

    void WriteRoute() {
        Root->SetStringField(TEXT("bikeFleet"), FString(UTF8_TO_TCHAR(Mode.Bikes.encode().c_str())));
        Num(TEXT("weather"), Mode.Weather);
        Num(TEXT("weatherMode"), Mode.WeatherMode);
        Num(TEXT("zoom"), Mode.Zoom);
        Num(TEXT("camera"), Mode.CameraStyle);
        Num(TEXT("lights"), Mode.bLights ? 1 : 0);
        Num(TEXT("railPan"), Mode.RailPan);
        Num(TEXT("railPitch"), Mode.RailPitch);
        Num(TEXT("rideElapsed"), Mode.WorldTime - Mode.RailStartWorld);
        if (Mode.bRide)
            Num(TEXT("railManual"), Mode.bRailManual ? 1 : 0);
        Num(TEXT("trackedBike"), Mode.TrackedBike);
        if (Mode.bReturnLater && Mode.Bikes.onQuest())
            Num(TEXT("recoveryLater"), 1);
        if (Mode.Pin.IsSet && Mode.Pin.ParkingPost >= 0 && Mode.AfterParking.IsSet) {
            Root->SetStringField(TEXT("walkPinName"), Mode.AfterParking.Label);
            Root->SetObjectField(TEXT("walkPin"),
                                 WritePose({Mode.AfterParking.Location, Mode.AfterParking.Height, 0}));
        }
        if (Mode.Pin.IsSet) {
            if (Mode.Pin.ParkingPost >= 0)
                Root->SetNumberField(TEXT("parkingPost"), nl::City::savedPost(Mode.Pin.ParkingPost));
            Root->SetStringField(TEXT("pinName"), Mode.Pin.Label);
            Root->SetObjectField(TEXT("pin"), WritePose({Mode.Pin.Location, Mode.Pin.Height, 0}));
        }
    }

    void WriteStudent() {
        Num(TEXT("gender"), Mode.Person.Gender);
        Num(TEXT("jacket"), Mode.Person.Jacket);
        Num(TEXT("pants"), Mode.Person.Pants);
        Num(TEXT("bag"), Mode.Person.Bag);
        Num(TEXT("hair"), Mode.Person.Hair);
        Num(TEXT("glasses"), Mode.Person.Glasses ? 1 : 0);
        Num(TEXT("college"), Mode.Person.College);
        Num(TEXT("time"), Mode.Sim->skytime);
        Num(TEXT("quest"), Mode.QuestStep);
        Num(TEXT("gate"), Mode.PassedGate);
        Num(TEXT("photoCount"), Mode.PhotoCount);
        Num(TEXT("angle"), Mode.ViewYaw);
        Num(TEXT("pitch"), Mode.ViewPitch);
        Num(TEXT("first"), Mode.bFirst ? 1 : 0);
        Num(TEXT("step"), Mode.OnRoute);
        Num(TEXT("stationPath"), Mode.StationPath);
        Num(TEXT("driving"), Mode.Sim->driving);
    }

    void WritePass() {
        const auto& pass = Mode.Sim->metro;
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
    }

    void WritePatrol() {
        Num(TEXT("escort"), nl::City::savedPost(Mode.Sim->escort));
        Num(TEXT("escortSide"), Mode.Sim->escortSide);
        Num(TEXT("watchClock"), Mode.Sim->duty);
        Num(TEXT("watchAlert"), nl::City::savedPost(Mode.Sim->alerted));
        Num(TEXT("watchCooldown"), Mode.Sim->attention);
        Num(TEXT("quietTime"), Mode.Sim->slipping ? Mode.Sim->rushLeft : 0.0);
        if (Mode.Bikes.wallRoute && Mode.Bikes.stage == 2)
            Root->SetObjectField(TEXT("wallGoal"), WritePose(Mode.Bikes.wallGoal));
    }

    nl::Pose WriteMotion(bool betweenSupports) {
        Num(TEXT("walked"), Mode.Sim->metres);
        Num(TEXT("driven"), Mode.Sim->driven);
        const auto supported = betweenSupports        ? Mode.Sim->traversal.safePose()
                               : Mode.School.active() ? Mode.Sim->player
                                                      : Mode.Sim->getSafeSavePose();
        Num(TEXT("walkX"), betweenSupports ? 0.0 : Mode.Sim->walking.x);
        Num(TEXT("walkZ"), betweenSupports ? 0.0 : Mode.Sim->walking.z);
        Num(TEXT("lift"), betweenSupports ? 0.0 : Mode.Sim->lift);
        Num(TEXT("stride"), Mode.Sim->cadence);
        Num(TEXT("motion"), betweenSupports ? 0.0 : Mode.Sim->motion);
        Num(TEXT("grounded"), betweenSupports || Mode.Sim->onFloor ? 1 : 0);
        return supported;
    }

    void WriteSettings() {
        Num(TEXT("guide"), Mode.bGuide ? 1 : 0);
        Num(TEXT("volume"), Mode.SoundVolume);
        Num(TEXT("music"), Mode.bMusic ? 1 : 0);
        Num(TEXT("quality"), Mode.Quality);
        Num(TEXT("worldTime"), Mode.WorldTime);
    }

    void WriteTrain() {
        Num(TEXT("ride"), Mode.bRide ? 1 : 0);
        Num(TEXT("stop"), Mode.Train->target);
        Num(TEXT("direction"), Mode.Train->direction);
        Num(TEXT("phase"), int(Mode.Train->phase));
        Num(TEXT("railTime"), Mode.Train->time);
        Num(TEXT("railDur"), Mode.Train->duration);
        Num(TEXT("railPosition"), Mode.Train->position);
        Num(TEXT("railDoor"), Mode.Train->door);
        Num(TEXT("railSpeed"), Mode.Train->speed);
        Num(TEXT("railStart"), Mode.Train->start);
        Num(TEXT("railEnd"), Mode.Train->end);
    }

    void WriteBuilding(const nl::Pose& supported, bool betweenSupports) {
        // Optional, so pre-interior v2 and v3 journeys remain readable. Room
        // controls are stored even after walking back out of a building.
        if (Mode.School.card.title >= 0) {
            Num(TEXT("libraryTitle"), Mode.School.card.title);
            Num(TEXT("libraryPages"), Mode.School.card.pages);
            Num(TEXT("libraryRead"), Mode.School.card.finished);
        }
        if (Mode.School.library() && Mode.School.card.north)
            Num(TEXT("libraryNorth"), 1.0);
        if (Mode.School.mingde())
            Num(TEXT("mingdeLayout"), Mode.School.northMingde ? 2 : 1);
        if (Mode.School.active()) {
            Num(TEXT("schoolSite"), Mode.School.site);
            Num(TEXT("schoolFloor"), Mode.School.level);
            Num(TEXT("schoolSteps"), Mode.School.between);
            Num(TEXT("schoolSeat"), Mode.School.seat);
            const auto savedLocal =
                betweenSupports ? Mode.School.building().local(supported.p) : Mode.School.pos;
            Num(TEXT("schoolX"), savedLocal.x);
            Num(TEXT("schoolZ"), savedLocal.z);
            Num(TEXT("aisleX"), Mode.School.beforeSeat.x);
            Num(TEXT("aisleZ"), Mode.School.beforeSeat.z);
            Num(TEXT("roomGoal"), Mode.GuidedRoom);
        }
        FString switches;
        for (const auto& v : Mode.School.states)
            switches.AppendChar(TCHAR('0' + v.slide + 1 + (v.dim ? 5 : 0)));
        while (!switches.IsEmpty() && switches[switches.Len() - 1] == TCHAR('0'))
            switches.LeftChopInline(1, EAllowShrinking::No);
        if (!switches.IsEmpty())
            Root->SetStringField(TEXT("roomControls"), switches);
    }

    void WriteVehicles() {
        TArray<TSharedPtr<FJsonValue>> Vehicles;
        for (const auto& Car : Mode.Sim->cars) {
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
    }

    void WriteActivities() {
        nl::bag_save::Write(*Root, Mode.Bag);
        if (Mode.Line.ready()) {
            const auto& s = Mode.Line.state;
            TArray<TSharedPtr<FJsonValue>> bus;
            for (double v : {s.phase, double(s.waiting), double(s.aboard), double(s.requested),
                             double(s.exitStop), s.pace})
                bus.Add(MakeShared<FJsonValueNumber>(v));
            Root->SetArrayField(TEXT("eastLoop"), MoveTemp(bus));
        }
        nl::study_save::Write(*Root, Mode.Journal, Mode.WeatherLessons);
        nl::term_save::Write(*Root, Mode.Semester);
        nl::contact_save::Write(*Root, Mode.Contacts);
        nl::field_save::Write(*Root, Mode.FieldBook);
        if (Mode.QuestStep >= 3 && Mode.Edition.valid()) {
            TArray<TSharedPtr<FJsonValue>> row;
            for (const int n : Mode.Edition.save())
                row.Add(MakeShared<FJsonValueNumber>(n));
            Root->SetArrayField(TEXT("firstIssue"), MoveTemp(row));
            if (!Mode.IssuePhoto.IsEmpty())
                Root->SetStringField(TEXT("issuePhoto"), Mode.IssuePhoto);
        }
        if (Mode.School.social()) {
            Num(TEXT("commonLights"), Mode.School.commonRoom.dim ? 1 : 0);
            if (nl::commons::kitchen(Mode.School.site))
                Num(TEXT("tray"), Mode.Tray);
        }
    }

    FString Encode() {
        Num(TEXT("waterfrontRevision"), 1);
        Num(TEXT("mingdeShopRevision"), 1);
        Num(TEXT("version"), 3);
        Root->SetStringField(TEXT("name"), Mode.Person.Name);
        if (!Mode.bSandbox && !nl::break_save::Write(*Root, Mode.Damage))
            return {};
        WriteRecords();
        WriteRoute();
        WriteStudent();
        WritePass();
        WritePatrol();
        const bool betweenSupports = Mode.Sim->traversal.active() || Mode.Sim->traversal.armed;
        const auto supported = WriteMotion(betweenSupports);
        WriteSettings();
        WriteTrain();
        WriteBuilding(supported, betweenSupports);
        Root->SetObjectField(TEXT("player"), WritePose(supported));
        WriteVehicles();
        WriteActivities();
        FString Text;
        FJsonSerializer::Serialize(Root, TJsonWriterFactory<>::Create(&Text));
        return Text;
    }
};
} // namespace

FString ANingliuMode::SaveText() const {
    return FJourneyWriter{*this}.Encode();
}
