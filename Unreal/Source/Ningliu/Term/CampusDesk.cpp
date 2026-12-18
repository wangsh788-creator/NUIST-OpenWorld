#include "NingliuMode.h"
#include "Input/FrameInput.h"

namespace key = nl::desk;

int ANingliuMode::SeatedCourse() const {
    return School.active() && School.seat >= 0 ? nl::directory::course(School.site) : -1;
}

nl::term::Stop ANingliuMode::CampusStop() const {
    if (!Sim || School.active() || bRide || Line.state.aboard || Sim->driving >= 0 || !Sim->onFloor ||
        Sim->inWater || Flight.flying || StationPath >= 0 || Kit.mounted())
        return nl::term::Stop::None;
    const auto& foot = Sim->player;
    return nl::term::nearby(foot.p.x, foot.p.z, foot.h);
}

bool ANingliuMode::MayWait() const {
    return Sim && (bSandbox || StoryLive()) && !Record.pending() && !Response.current() && !Track.active() &&
           !Court.active() && !Sports.active() && !Bikes.toss.active() && !bRide && !Line.state.aboard &&
           Line.state.waiting < 0 && !Flight.flying && Sim->driving < 0 && StationPath < 0 &&
           !Sim->metro.inside() && !Sim->metro.live() && !Sim->inWater && !Sim->forcing && Sim->escort < 0 &&
           !Kit.active() && !Semester.card.courier.busy();
}

void ANingliuMode::SyncTermClock(bool nextDay) {
    if (!Sim)
        return;
    const int minute = int(CurrentTime());
    if (minute == AcademicMinute && !nextDay)
        return;
    auto& job = Semester.card.courier;
    const bool accepted = job.busy();
    if ((nextDay || AcademicMinute - minute > 720) && Semester.day + 1 < nl::term::termDays)
        Semester.advance(FMath::Max(0, AcademicMinute), {Semester.day + 1, minute});
    else
        job.expire(minute);
    AcademicMinute = minute;
    if (accepted && !job.busy())
        Note(TEXT("配送已超时，可在「我的学期」重新接单。"), 3.3);
}

bool ANingliuMode::ClubResult(int id) {
    if (!Semester.social.finish(id))
        return false;
    Scene.Sound(TEXT("stamp"), 0.42 * SoundVolume);
    Note(FString::Printf(TEXT("%s  ·  %s完成    好感 +15"), UTF8_TO_TCHAR(nl::term::clubs[id].title),
                         UTF8_TO_TCHAR(nl::term::clubs[id].event)),
         4.0);
    return true;
}

void ANingliuMode::DeskNote(const FString& message, bool error) {
    DeskMessage = message;
    bDeskError = error;
}

void ANingliuMode::SaveSemester(const FString& message) {
    DeskNote(message);
    Scene.Sound(TEXT("stamp"), 0.29 * SoundVolume);
    if (!bSandbox && (!bTest || !VerificationSlots.IsEmpty()) && !Save(false))
        DeskNote(TEXT("本次更改暂留在游戏中，旅程未写入。请返回后按 F6 重试。"), true);
}

void ANingliuMode::OpenSemester() {
    using namespace nl::term;
    if (!bGameStarted || !Sim || (Page != ENLPage::Play && Page != ENLPage::Phone))
        return;
    if (Record.pending() || Sim->traversal.active() || Sim->traversal.armed || Bikes.toss.active() ||
        Action.drill.active() || Court.active() || Sports.active() || Track.active() || bRide ||
        Action.posing() || Bump.active() || Sim->metro.live() || Kit.active()) {
        Note(TEXT("先结束当前动作，再按 = 打开我的学期。"));
        return;
    }
    SyncTermClock();
    Desk.fromPhone = Page == ENLPage::Phone;
    Desk.select(Desk.page);
    DeskNote({});
    ToastTime = 0.0;
    const auto here = CampusStop();
    const auto& order = Semester.card.courier;
    const int classroom = School.active() ? nl::directory::course(School.site) : -1;
    if (courseId(classroom)) {
        Desk.page = key::Page::Week;
        Desk.course = classroom;
    } else if (School.library() || (order.busy() && here == order.goal())) {
        Desk.page = key::Page::Work;
    } else if (here == Stop::Dicos || here == Stop::Coffee) {
        Desk.page = key::Page::Card;
    } else if (here == Stop::Square && (bSandbox || StoryLive())) {
        Desk.page = key::Page::Friends;
    }
    Open(ENLPage::Semester);
}

void ANingliuMode::MarkDestination(nl::term::Stop stop, int course) {
    using namespace nl::term;
    FNLGoal destination;
    if (courseId(course)) {
        const auto& c = courses[course];
        const auto entrance = nl::teachingSite(c.site).outside(0.84);
        destination = {entrance.p, FString(UTF8_TO_TCHAR(c.hall)) + TEXT("  ·  ") + UTF8_TO_TCHAR(c.name),
                       entrance.h, true};
    } else if (stop != Stop::None) {
        const auto& p = place(stop);
        destination = {{p.x, p.z}, FString(UTF8_TO_TCHAR(p.name)), p.height, true};
    } else
        return;
    ClearPin();
    Pin = destination;
    RouteMode = -1;
    Open(ENLPage::Map);
    const auto from = Sim->focus().p;
    MapCenter = (from + Pin.Location) * 0.5;
    MapSize = nl::clamp((from - Pin.Location).len() * 2.2, 225.0, 3900.0);
    if (School.active())
        Note(TEXT("按 M 收起地图，按 R 回到楼外再出发。"));
    else
        Note(TEXT("目的地  ·  ") + Pin.Label, 2.2);
}

void ANingliuMode::SemesterAction(int code) {
    if (code == key::Open)
        return OpenSemester();
    if (Page != ENLPage::Semester || !Sim || !bGameStarted)
        return;
    Hover = -1;
    Clicks.Reset();
    DeskNote({});
    if (code == key::Close || code == key::Back) {
        if (Desk.pending || Desk.paper >= 0 || Desk.letter) {
            Desk.select(Desk.page);
            return;
        }
        Open(Desk.fromPhone && code == key::Back ? ENLPage::Phone : ENLPage::Play);
        KeyDelay = 0.11;
        return;
    }
    if (Desk.pending) {
        if (code == key::Confirm)
            ChangeDate(Desk.pending);
        return;
    }
    if (Desk.paper >= 0) {
        if (code >= key::FirstAnswer && code < key::FirstAnswer + 9)
            StudyAtDesk(code);
        return;
    }
    if (Desk.letter)
        return;
    if (code >= key::Week && code <= key::Transcript) {
        Desk.select(key::Page(code - key::Week));
        return;
    }
    if (Desk.page == key::Page::Week || Desk.page == key::Page::Results)
        StudyAtDesk(code);
    else if (Desk.page == key::Page::Friends)
        FriendsAtDesk(code);
    else
        WorkAtDesk(code);
}

void ANingliuMode::ReadSemesterKeys(const FNLInputFrame& keys) {
    const auto send = [&](int code) {
        SemesterAction(code);
    };
    if (keys.back || keys.press(EKeys::RightMouseButton))
        return send(key::Back);
    if (keys.press(EKeys::Equals) || keys.press(EKeys::Tab))
        return send(key::Close);
    if (Desk.pending || Desk.letter) {
        if (keys.confirm)
            send(Desk.letter ? key::Back : key::Confirm);
        return;
    }
    const FKey digits[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five};
    if (Desk.paper >= 0) {
        const auto& row = Semester.studies.rows[Desk.paper];
        if (row.submitted() && keys.confirm)
            return send(key::Back);
        for (int i = 0; i < 3 && !row.submitted(); ++i)
            if (keys.press(digits[i]))
                return send(key::FirstAnswer + row.answers() * 3 + i);
        return;
    }
    for (int i = 0; i < 5; ++i)
        if (keys.press(digits[i]))
            return send(key::Week + i);
    if (keys.prev || keys.next)
        return send(key::Week + (int(Desk.page) + (keys.prev ? 4 : 1)) % 5);
    if (keys.up || keys.down || keys.scroll) {
        const bool prev = keys.up || keys.scroll > 0;
        if (Desk.page == key::Page::Friends)
            return send(key::FirstFriend + (Desk.roommate + (prev ? 2 : 1)) % 3);
        if (Desk.page == key::Page::Week || Desk.page == key::Page::Results) {
            constexpr int n = nl::term::count;
            return send(key::FirstCourse + (Desk.course + (prev ? n - 1 : 1)) % n);
        }
    }
    if (Desk.page == key::Page::Week) {
        if (keys.press(EKeys::M))
            return send(key::Route);
        if (keys.press(EKeys::T))
            return send(key::Wait);
        if (keys.confirm)
            return send(Semester.studies.rows[Desk.course].enrolled ? key::Attend : key::Enrol);
    }
}
