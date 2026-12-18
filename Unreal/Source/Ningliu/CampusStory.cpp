#include "CampusStory.h"
#include "NingliuMode.h"
#include "LibraryPages.h"

namespace {
using StoryBeat = nl::story::Beat;

FString IssueText(const char* s) {
    return FString(UTF8_TO_TCHAR(s));
}
}

int ANingliuMode::StorySite() const {
    if (!StoryLive())
        return -1;
    switch (Edition.beat) {
        case StoryBeat::Keys:
        case StoryBeat::Frame:
        case StoryBeat::Lights:
            return nl::commons::home;
        case StoryBeat::Dinner:
        case StoryBeat::Table:
            return nl::commons::dining;
        case StoryBeat::Lesson:
            return nl::mingde::index;
        case StoryBeat::Shelf:
            return nl::librarySite;
        default:
            return -1;
    }
}

FNLGoal ANingliuMode::StoryGoal() const {
    if (!StoryLive())
        return {};
    const int id = StorySite(), index = Edition.sampleSite();
    if (id >= 0) {
        const auto door = nl::teachingSite(id).outside();
        return {door.p, SchoolName(id), door.h, true};
    }
    if (index >= 0) {
        const auto& place = nl::WeatherNotebook::site(index);
        return {place.spot.p, IssueText(place.name), place.spot.h, true};
    }
    if (Edition.beat == StoryBeat::Reunion)
        return {{-1527.39, 253.4}, TEXT("气象楼南广场"), 0.055, true};
    return {};
}

FString ANingliuMode::StoryLabel() const {
    if (!StoryLive())
        return TEXT("新生报到");
    if (Edition.done())
        return TEXT("创刊号已送达");
    return IssueText(Edition.chapter().title);
}

FString ANingliuMode::StoryTask() const {
    if (!StoryLive())
        return TEXT("与三位室友在气象楼前合影");
    if (Edition.done())
        return TEXT("主线完成    B  翻阅创刊号");
    if (Edition.editing())
        return TEXT("B   ") + IssueText(Edition.task());
    if (School.active() && StorySite() == School.site) {
        switch (Edition.beat) {
            case StoryBeat::Keys:
                return TEXT("选个床位，按 F 放下行李");
            case StoryBeat::Frame:
                return TEXT("到") + IssueText(nl::story::beds[Edition.bed]) + TEXT("摆好合影");
            case StoryBeat::Dinner:
                return TEXT("到亮灯的取餐窗口点餐");
            case StoryBeat::Table:
                return TEXT("到左手边靠窗的室友桌入座");
            case StoryBeat::Lights:
                return TEXT("回") + IssueText(nl::story::beds[Edition.bed]) + TEXT("睡到明早");
            case StoryBeat::Lesson:
                return School.seat < 0 ? TEXT("找一间教室，按 F 入座") : TEXT("按 O 完成天气课三道题");
            case StoryBeat::Shelf:
                return TEXT("按 G 选书，读到第二页");
            default:
                break;
        }
    }
    return IssueText(Edition.task());
}

bool ANingliuMode::StoryGather() {
    if (!StoryLive() || Edition.beat < StoryBeat::Lesson || Edition.beat > StoryBeat::Report)
        return false;
    const auto& card = School.card;
    int read = -1;
    if (card.title >= 0 && card.title < 14 && (card.finished & (1 << card.title)))
        read = card.title;
    else
        for (int i = 0; i < 14; ++i)
            if (card.finished & (1 << i)) {
                read = i;
                break;
            }
    return Edition.gather({WeatherLessons.entry(nl::mingde::index).completed(), read, FieldBook.entry(3).latest,
                           FieldBook.entry(Edition.station()).latest});
}

void ANingliuMode::StoryTick() {
    if (!StoryLive())
        return;
    if (InFinale()) {
        if (PhaseSeconds >= 15.0)
            StoryAction(nl::ui::ConfirmLetter);
        return;
    }
    const int sample = Edition.sampleSite();
    if (StoryGather()) {
        if (sample >= 0 && FieldBook.tracked() == sample && Edition.sampleSite() != sample)
            FieldBook.track(-1);
        StoryDone();
    }
}

void ANingliuMode::StoryDone(bool announce) {
    bStoryMistake = false;
    Lessons.Dirty = true;
    if (announce) {
        Scene.Sound(TEXT("message"), 0.285 * SoundVolume);
        Note(StoryLabel() + TEXT("    ·    ") + StoryTask() +
                 (Edition.editing() || Edition.done() ? TEXT("") : TEXT("     B 来信")),
             4.2);
    }
    if (!bSandbox)
        Save(false);
}

int ANingliuMode::StoryOptions() const {
    if (!StoryLive() || StoryPanel != 1)
        return 0;
    switch (Edition.beat) {
        case StoryBeat::Frame:
        case StoryBeat::Copy:
        case StoryBeat::Proof:
        case StoryBeat::Title:
            return 3;
        case StoryBeat::Table:
            return 2;
        case StoryBeat::Keys:
        case StoryBeat::Dinner:
        case StoryBeat::Lights:
        case StoryBeat::Reunion:
            return 1;
        default:
            return 0;
    }
}

FString ANingliuMode::StoryChoice(int i) const {
    if (i < 0 || i >= StoryOptions())
        return {};
    switch (Edition.beat) {
        case StoryBeat::Keys: {
            const int bed = nl::commons::byBed(School.pos);
            return bed >= 0 ? TEXT("选") + IssueText(nl::story::beds[bed]) + TEXT("，放下行李") : FString{};
        }
        case StoryBeat::Frame:
            return IssueText(nl::story::captions[i]);
        case StoryBeat::Dinner: {
            const int dish = nl::commons::byWindow(School.pos);
            return dish >= 0 ? TEXT("来一份") + IssueText(nl::story::dishes[dish]) : FString{};
        }
        case StoryBeat::Table:
            return i == 0 ? TEXT("跟小岑去主田径场测风") : TEXT("和阿砚在图书馆旁记雨");
        case StoryBeat::Lights:
            return TEXT("关灯，一觉睡到 07:42");
        case StoryBeat::Copy:
            return FString::Printf(TEXT("%.1f °C"), Edition.option(i) * 0.1);
        case StoryBeat::Proof:
            return Edition.rain() ? FString::Printf(TEXT("%.1f mm"), Edition.option(i) * 0.1)
                                  : IssueText(nl::WeatherNotebook::direction(Edition.option(i))) + TEXT("风");
        case StoryBeat::Title:
            return TEXT("《") + IssueText(nl::story::titles[i]) + TEXT("》");
        case StoryBeat::Reunion:
            return TEXT("把第一份小报分给室友");
        default:
            return {};
    }
}

void ANingliuMode::StoryPrompt(int choice) {
    if (!StoryLive())
        return;
    bStoryMistake = false;
    StoryPanel = 1;
    StoryCursor = 0;
    HistoryPage = int(Edition.beat);
    if (choice >= 0 && choice < StoryOptions())
        StoryCursor = choice;
    ToastTime = 0.0;
    Open(ENLPage::Story);
}

void ANingliuMode::PlayFinale(bool replay) {
    if (!StoryLive() || !Edition.done())
        return;
    if (bRide || Line.state.aboard || School.active() || Sim->driving >= 0 || Sim->metro.inside() ||
        Sim->inWater || Sports.active() || Track.active() || Court.active() || Bump.active() ||
        Action.drill.active() || Sim->traversal.active() || Sim->traversal.armed || Bikes.toss.active() ||
        Sim->posture.active() || Action.posing()) {
        Note(TEXT("结束当前动作，回到室外步行即可重看片尾。"), 2.6);
        return;
    }
    StoryPanel = 3;
    StoryCursor = 0;
    ToastTime = 0.0;
    bViewSet = false;
    Open(ENLPage::Story);
    Scene.Sound(TEXT("message"), (replay ? 0.22 : 0.32) * SoundVolume, 1.15);
}

void ANingliuMode::StoryAction(int code) {
    if (!StoryLive())
        return;
    if (code == nl::ui::Letters || code == nl::ui::RereadLetters) {
        if (code == nl::ui::Letters && Edition.editing()) {
            StoryPrompt();
            return;
        }
        HistoryPage = int(Edition.beat);
        StoryCursor = 0;
        bStoryMistake = false;
        StoryPanel = Edition.done() && code == nl::ui::Letters ? 2 : 0;
        ToastTime = 0.0;
        Open(ENLPage::Story);
        return;
    }
    if (Page != ENLPage::Story)
        return;
    if (InFinale()) {
        if (code == nl::ui::ConfirmLetter || code == nl::ui::CloseLetters) {
            StoryPanel = 2;
            bViewSet = false;
            Open(ENLPage::Story);
            ToastTime = 0.0;
        }
        return;
    }
    if (code == nl::ui::CloseLetters) {
        Open(ENLPage::Play);
        bViewSet = false;
        return;
    }
    if (code == nl::ui::ReplayEnding && StoryPanel == 2) {
        PlayFinale(true);
        return;
    }
    if (code == nl::ui::SaveIssue && ViewingIssue()) {
        ToastTime = 0.0;
        Capture();
        return;
    }
    if (code == nl::ui::ChangeFieldSite && StoryPanel == 0 && HistoryPage == int(Edition.beat) &&
        Edition.changeRoute()) {
        HistoryPage = int(Edition.beat);
        StoryAction(nl::ui::ReadIssue);
        StoryDone(false);
        return;
    }
    if (code == nl::ui::PreviousLetter || code == nl::ui::NextLetter) {
        const int dir = code == nl::ui::PreviousLetter ? -1 : 1;
        if (StoryPanel == 0)
            HistoryPage = (HistoryPage + dir + int(Edition.beat) + 1) % (int(Edition.beat) + 1);
        else if (StoryOptions() > 0) {
            StoryCursor = (StoryCursor + dir + StoryOptions()) % StoryOptions();
            bStoryMistake = false;
        }
        return;
    }
    if (code == nl::ui::ReadIssue || (code == nl::ui::ConfirmLetter && StoryPanel == 0)) {
        if (Edition.editing() || Edition.done()) {
            StoryAction(nl::ui::Letters);
            return;
        }
        if (TrackingRecovery() && CanPauseRecovery())
            TrackRecovery(false);
        ClearPin();
        Contacts.track(-1);
        FieldBook.track(-1);
        Open(ENLPage::Play);
        UpdateMission();
        Note(StoryTask(), 2.6);
        return;
    }
    if (StoryPanel == 2) {
        if (code == nl::ui::ConfirmLetter)
            Open(ENLPage::Play);
        return;
    }
    const int i = code == nl::ui::ConfirmLetter ? StoryCursor : code - nl::ui::FirstStoryChoice;
    if (StoryPanel != 1 || i < 0 || i >= StoryOptions())
        return;
    const auto phase = Edition.beat;
    if (phase == StoryBeat::Reunion) {
        if (CanMeetFriends() && Edition.handOut(int(CurrentTime()))) {
            StoryDone(false);
            PlayFinale(false);
        }
        return;
    }
    if (Edition.editing()) {
        if (!Edition.choose(i)) {
            bStoryMistake = true;
            StoryCursor = i;
            Scene.Sound(TEXT("latch"), 0.19 * SoundVolume, 0.87);
            return;
        }
        if (Edition.editing()) {
            StoryDone(false);
            StoryPrompt();
            Scene.Sound(TEXT("message"), 0.192 * SoundVolume, 1.12);
            return;
        }
    } else {
        if (!School.social() || School.site != StorySite())
            return;
        const int bed = nl::commons::byBed(School.pos), dish = nl::commons::byWindow(School.pos);
        if (phase == StoryBeat::Keys) {
            if (!Edition.choose(bed))
                return;
        } else if (phase == StoryBeat::Frame) {
            if (bed != Edition.bed || !Edition.choose(i))
                return;
        } else if (phase == StoryBeat::Dinner) {
            if (!Edition.choose(dish))
                return;
            Tray = dish;
        } else if (phase == StoryBeat::Table) {
            if (School.seat != nl::commons::reserved || Tray != Edition.meal || !Edition.choose(i))
                return;
            Sim->skytime = std::fmod(Sim->skytime + 21.0, 1440.0);
            Tray = -1;
        } else if (phase == StoryBeat::Lights) {
            if (!Edition.wake(bed))
                return;
            Sim->skytime = 462.0;
            SyncTermClock(true);
            School.commonRoom.dim = false;
            StoryGather();
        } else
            return;
    }
    Open(ENLPage::Play);
    StoryDone();
}

FString ANingliuMode::SocialHint() const {
    const bool quest = StoryLive() && School.site == StorySite();
    if (nl::commons::dorm(School.site)) {
        const int bed = nl::commons::byBed(School.pos);
        if (bed >= 0) {
            if (quest && Edition.beat == StoryBeat::Keys)
                return TEXT("F 放下行李    L 顶灯    Y 导览");
            if (quest && bed == Edition.bed) {
                if (Edition.beat == StoryBeat::Frame)
                    return TEXT("F 摆好合影    L 顶灯    Y 导览");
                if (Edition.beat == StoryBeat::Lights)
                    return TEXT("F 休息到明早    L 顶灯    Y 导览");
            }
            if (!StoryLive() || bed == Edition.bed)
                return TEXT("G 小睡一小时    L 顶灯    Y 导览");
            return TEXT("室友的床位    L 顶灯    Y 导览");
        }
    }
    const bool hall = nl::commons::kitchen(School.site);
    if (School.seat >= 0) {
        if (quest && Edition.beat == StoryBeat::Table && School.seat == nl::commons::reserved)
            return TEXT("F 起身    G 和室友商量    L 灯光");
        if (hall && Tray >= 0 && !quest)
            return TEXT("F 起身    G 用餐    A / D 换座    L 灯光");
        if (!hall)
            return TEXT("F 起身    G 自习半小时    A / D 换座    L 台灯");
        return TEXT("F 起身    A / D 换座    L 灯光    Y 导览");
    }
    if (School.byDoor())
        return TEXT("F 出楼    Y 室内导览    V 视角");
    if (hall) {
        const int dish = nl::commons::byWindow(School.pos);
        if (dish >= 0)
            return quest && Edition.beat == StoryBeat::Table
                       ? TEXT("餐盘在手上了    Y 查看室友桌")
                       : TEXT("F ") + IssueText(nl::story::dishes[dish]) + TEXT("    Y 导览    V 视角");
    }
    if (School.closestSeat() >= 0)
        return TEXT("F 入座    L 灯光    Y 导览    V 视角");
    return TEXT("Y 导览    V 视角    L 灯光    R 出楼");
}

void ANingliuMode::SocialAction(int code) {
    if (code == nl::ui::LeaveBuilding) {
        LeaveSchool();
        return;
    }
    const bool home = nl::commons::dorm(School.site), hall = nl::commons::kitchen(School.site);
    const bool quest = StoryLive() && School.site == StorySite();
    const bool dinner = quest && Edition.beat == StoryBeat::Table;
    auto syncSeat = [&]() {
        School.sync(*Sim);
        SchoolSeatTime = Seconds;
        ViewYaw = School.facing;
        ViewIdle = 0.0;
        ViewPitch = School.seat >= 0 ? -0.166 : -0.097;
        Lessons.Dirty = true;
        bViewSet = false;
        ToastTime = 0.0;
        Scene.Sound(TEXT("step_alt"), 0.134 * SoundVolume);
    };
    const int bed = nl::commons::byBed(School.pos), dish = nl::commons::byWindow(School.pos);
    if (code == nl::ui::InteractIndoors) {
        if (School.seat >= 0) {
            School.stand();
            syncSeat();
            return;
        }
        if (School.byDoor()) {
            LeaveSchool();
            return;
        }
        if (home) {
            if (bed < 0) {
                Note(TEXT("走到床边，按 Y 看床位。"), 2.0);
                return;
            }
            if (quest && (Edition.beat == StoryBeat::Keys || Edition.bed == bed)) {
                StoryPrompt();
                return;
            }
            if (StoryLive() && Edition.bed != bed)
                Note(TEXT("这是室友的床位。你的行李在") + IssueText(nl::story::beds[Edition.bed]) + TEXT("。"),
                     2.4);
            else
                Note(TEXT("床头有自己的书和合影。按 G 小睡一小时。"), 2.3);
            return;
        }
        if (hall && dish >= 0) {
            if (quest && !dinner) {
                StoryPrompt();
                return;
            }
            if (dinner) {
                Tray = Edition.meal;
                Note(TEXT("室友已经在窗边等你，按 Y 看座位。"), 2.4);
                return;
            }
            Tray = dish;
            Lessons.Dirty = true;
            Scene.Sound(TEXT("latch"), 0.198 * SoundVolume);
            Note(IssueText(nl::story::dishes[dish]) + TEXT("    ·    找空座坐下，按 G 用餐。"), 2.7);
            return;
        }
        const int chair = School.closestSeat();
        if (!School.sit(chair)) {
            Note(hall ? TEXT("靠近取餐窗口或空座，按 Y 查看位置。") : TEXT("走到书桌的空座旁，按 F 自习。"),
                 2.2);
            return;
        }
        syncSeat();
        if (dinner && School.seat == nl::commons::reserved && Tray == Edition.meal)
            StoryPrompt();
        else if (dinner)
            Note(TEXT("室友在左边窗旁，按 Y 看亮色座位。"), 2.2);
        return;
    }
    if (code == nl::ui::SeatLeft || code == nl::ui::SeatRight) {
        if (School.changeSeat(code == nl::ui::SeatLeft ? -1 : 1))
            syncSeat();
        return;
    }
    if (code == nl::ui::ToggleRoomLight) {
        auto& dim = School.commonRoom.dim;
        dim = !dim;
        Lessons.Dirty = true;
        Scene.Sound(TEXT("latch"), 0.14 * SoundVolume);
        Note(dim ? TEXT("夜灯模式") : TEXT("灯已打开"), 1.45);
        return;
    }
    if (code != nl::ui::RoomActivity)
        return;
    auto waitHere = [&](double minutes, const TCHAR* message) {
        Sim->skytime = std::fmod(Sim->skytime + minutes, 1440.0);
        Lessons.Dirty = true;
        Scene.Sound(TEXT("message"), 0.18 * SoundVolume);
        Note(message, 2.2);
        if (!bSandbox)
            Save(false);
    };
    if (home) {
        if (bed < 0 || (StoryLive() && Edition.bed != bed)) {
            Note(TEXT("在自己的床位旁可以休息。"), 1.9);
            return;
        }
        if (quest && Edition.beat == StoryBeat::Lights) {
            StoryPrompt();
            return;
        }
        waitHere(60.0, TEXT("小睡醒来    ·    一小时后"));
        return;
    }
    if (School.seat < 0) {
        Note(TEXT("先在空座旁按 F 坐下。"), 1.8);
        return;
    }
    if (!hall) {
        waitHere(30.0, TEXT("自习结束    ·    半小时后"));
        return;
    }
    if (dinner) {
        if (School.seat == nl::commons::reserved && Tray == Edition.meal)
            StoryPrompt();
        else
            Note(TEXT("按 Y 查看靠窗的室友桌。"), 2.0);
        return;
    }
    if (Tray < 0) {
        Note(TEXT("取餐窗口在餐厅里面，走近按 F 点单。"), 2.0);
        return;
    }
    Tray = -1;
    waitHere(15.0, TEXT("吃饱了    ·    十五分钟后"));
}
