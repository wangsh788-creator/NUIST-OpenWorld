#include "NingliuMode.h"

namespace key = nl::desk;
namespace {
using namespace nl::term;
FString At(Moment m) {
    return FString::Printf(TEXT("第 %d 周  %s  %02d:%02d"), m.week() + 1, UTF8_TO_TCHAR(weekdays[m.weekday()]),
                           m.minute / 60, m.minute % 60);
}

Moment destination(const Studies& book, int course, int action, Moment now) {
    if (action == key::Tomorrow)
        return {now.day + 1, 462};
    if (action == key::Finals)
        return {examMonday, 462};
    if (action != key::Wait || !courseId(course))
        return now;
    if (book.signedIn(course, now)) {
        Moment week{(now.week() + 1) * 7 + courses[course].weekday, courses[course].period().start};
        return week;
    }
    return nextSession(course, now);
}
} // namespace

void ANingliuMode::ChangeDate(int code) {
    using namespace nl::term;
    const bool confirmed = Desk.pending == code;
    Desk.pending = 0;
    if (!MayWait()) {
        if (!bSandbox && !StoryLive())
            return DeskNote(TEXT("先到气象楼完成入学合影，再调整学期时间。"), true);
        if (Semester.card.courier.busy())
            return DeskNote(TEXT("配送计时中，请先送达或取消订单。"), true);
        return DeskNote(TEXT("请在步行或就座时使用。追捕和活动期间无法快进。"), true);
    }
    if (code == key::Renew) {
        if (!Semester.canRenew())
            return DeskNote(TEXT("请先交齐本学期试卷。错过考试可在期末周的周末补考。"), true);
        if (!confirmed) {
            Desk.pending = code;
            return;
        }
        Semester.renew();
        Desk = {};
        Sim->skytime = AcademicMinute = 462;
        return SaveSemester(TEXT("新学期开始。校园卡余额、社团和室友关系都已保留。"));
    }
    const auto now = AcademicTime();
    const auto& row = Semester.studies.rows[Desk.course];
    if (code == key::Wait && (!row.enrolled || row.submitted()))
        return DeskNote(row.submitted() ? TEXT("这门课已经结课。") : TEXT("请先选入这门课。"), true);
    const auto next = destination(Semester.studies, Desk.course, code, now);
    if (!next.valid())
        return DeskNote(TEXT("已到期末周最后一天，考完可在成绩页开始新学期。"), true);
    if (next.stamp() <= now.stamp())
        return DeskNote(now.finals() ? TEXT("现在可以考试。请在对应教室坐下并打开试卷。")
                                     : TEXT("现在可以签到。请在对应教室坐下。"));
    if (!confirmed && next.day != now.day) {
        Desk.pending = code;
        Desk.target = next;
        DeskNote(At(next));
        return;
    }
    if (!Semester.advance(now.minute, next))
        return;
    Sim->skytime = AcademicMinute = next.minute;
    LastHour = next.minute / 60;
    Lessons.Dirty = true;
    const FString tip =
        next.finals() && !now.finals() ? TEXT("进入期末周    ·    ") : TEXT("时间已到    ·    ");
    SaveSemester(tip + At(next));
}

void ANingliuMode::StudyAtDesk(int code) {
    using namespace nl::term;
    if (code >= key::FirstCourse && code < key::FirstCourse + count) {
        Desk.course = code - key::FirstCourse;
        return;
    }
    auto& studies = Semester.studies;
    const auto now = AcademicTime();
    const int id = Desk.course;
    const auto& row = studies.rows[id];
    if (code == key::Review && row.submitted()) {
        Desk.paper = id;
        return;
    }
    if (Desk.page == key::Page::Results) {
        if (code == key::Renew || code == key::Finals || code == key::Tomorrow)
            ChangeDate(code);
        return;
    }
    if (code == key::Route)
        return MarkDestination(Stop::None, id);
    if (code == key::Wait || code == key::Tomorrow || code == key::Finals)
        return ChangeDate(code);
    if (code == key::Enrol) {
        switch (studies.toggle(id, now)) {
            case Registration::Added:
                return SaveSemester(TEXT("已选课，周课表已更新。"));
            case Registration::Dropped:
                return SaveSemester(TEXT("已退选。可在课程列表中换一门课。"));
            case Registration::Conflict:
                return DeskNote(FString::Printf(TEXT("与「%s」时间冲突，请先退选原课程。"),
                                                UTF8_TO_TCHAR(courses[studies.conflict(id)].name)),
                                true);
            case Registration::Required:
                return DeskNote(TEXT("本学期必修课不能退选。"), true);
            case Registration::Started:
                return DeskNote(TEXT("已签到或有作业成绩，不能再退选。"), true);
            default:
                return DeskNote(TEXT("本学期选课已结束。"), true);
        }
    }
    if (code == key::Attend) {
        if (!row.enrolled)
            return DeskNote(TEXT("请先选课。"), true);
        if (row.submitted()) {
            Desk.paper = id;
            return;
        }
        if (SeatedCourse() != id)
            return DeskNote(FString::Printf(TEXT("前往%s，在教室空座旁按 F 坐下，再按 =。"),
                                            UTF8_TO_TCHAR(courses[id].hall)),
                            true);
        if (!inSession(id, now))
            return DeskNote(TEXT("还没到时间。按 T 可快进至  ") + At(nextSession(id, now)), true);
        if (now.finals()) {
            Desk.paper = id;
            return;
        }
        if (!studies.checkIn(id, now, SeatedCourse()))
            return DeskNote(TEXT("本周已经签过到。关闭课表，按 O 可以练习。"));
        return SaveSemester(TEXT("签到成功。按 = 收起课表，再按 O 开始课堂练习。"));
    }
    if (code >= key::FirstAnswer && code < key::FirstAnswer + 9 && Desk.paper == id) {
        const int value = code - key::FirstAnswer;
        if (!studies.answer(id, now, SeatedCourse(), value / 3, value % 3))
            return;
        if (!row.submitted())
            return SaveSemester(TEXT("本题已提交。中途退出可在考试时段继续。"));
        SaveSemester(
            FString::Printf(TEXT("已交卷  ·  答对 %d / 3 题    总评 %d 分"), row.correct(id), row.mark(id)));
    }
}
