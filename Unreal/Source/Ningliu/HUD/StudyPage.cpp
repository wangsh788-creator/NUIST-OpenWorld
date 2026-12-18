#include "SemesterPage.h"
#include "Term/Finals.h"

namespace NingliuUI {
namespace key = nl::desk;
using namespace nl::term;

void SemesterPage::weekly() {
    heading(now.finals() ? TEXT("期末周") : TEXT("本周课表"), 42, 146);
    int credits = 0;
    for (int i = 0; i < count; ++i)
        if (term.studies.rows[i].enrolled)
            credits += courses[i].credits;
    label(FString::Printf(TEXT("已选 %d 学分    ·    %s"), credits,
                          now.finals() ? TEXT("周末全天可补考") : TEXT("16 周教学  +  1 周考试")),
          757, 146, 17, muted, false, 1);

    constexpr double left = 137, width = 124, first = 220, height = 73;
    block(42, 181, 715, 403, 0xfffefa);
    block(42, 181, 715, 39, 0xe6ece6);
    label(TEXT("节次"), 88, 201, 16, muted, true, 0.5);
    for (int day = 0; day < 5; ++day) {
        const double col = left + day * width;
        bool today = now.weekday() == day;
        if (today) {
            block(col, 181, width, 403, 0xeaf4eb);
            block(col, 181, width, 39, green);
        }
        label(u(weekdays[day]), col + width / 2, 201, 17, today ? White : muted, true, 0.5);
        block(col, 181, 1, 403, grid);
    }
    for (int slot = 0; slot < 5; ++slot) {
        const auto& bell = bells[slot];
        const double top = first + slot * height;
        rule(42, top, 715);
        label(u(bell.periods) + TEXT(" 节"), 88, top + 23, 16, navy, true, 0.5);
        label(time(bell.start), 88, top + 49, 15, muted, false, 0.5);
    }
    rule(42, 585, 715);
    for (int id = 0; id < count; ++id) {
        const auto& row = term.studies.rows[id];
        if (!row.enrolled)
            continue;
        const auto& c = courses[id];
        const double col = left + c.weekday * width + 4;
        const double top = first + c.slot * height + 4;
        const bool active = hit(key::FirstCourse + id, col, top, width - 8, height - 8) || desk.course == id;
        const bool done = now.finals() ? row.submitted() : term.studies.signedIn(id, now);
        const bool live = inSession(id, now) && !done;
        block(col, top, width - 8, height - 8,
              active          ? navy
              : live          ? 0xffefcc
              : id < required ? 0xdcefe8
                              : 0xe1eaf4);
        block(col, top, 4, height - 8, done ? 0x419e6c : live ? 0xef9145 : id < required ? 0x359c91 : 0x6586a6);
        label(u(c.name), col + 60, top + 21, 17, active ? White : text, true, 0.5, 102);
        label(done ? (now.finals() ? TEXT("已交卷") : TEXT("已签到")) : u(c.hall), col + 60, top + 46, 15,
              active ? mint
              : done ? green
                     : muted,
              done, 0.5, 99);
    }

    label(now.finals() ? TEXT("未交卷可在周六、周日补考。") : TEXT("开课前 10 分钟起可签到，至下课结束。"), 42,
          610, 16, muted);
    action(now.day + 1 < termDays ? key::Tomorrow : -1, TEXT("明早 07:42"), 42, 638, 188);
    action(now.finals() ? key::Transcript : key::Finals, now.finals() ? TEXT("查看成绩") : TEXT("前往期末周"),
           244, 638, 183);
    label(TEXT("T  等到上课     M  标记教室"), 757, 660, 17, muted, true, 1);
}

void SemesterPage::courseList() {
    block(782, 128, 1, 555, grid);
    heading(TEXT("课程列表"), 812, 146);
    label(now.finals() ? TEXT("已停止选课") : TEXT("必修 2 门    最多选修 4 门"), 1254, 146, 16, muted, false,
          1);
    for (int i = 0; i < count; ++i) {
        const auto& row = term.studies.rows[i];
        const double left = 812 + 227 * (i % 2), top = 181 + (i / 2) * 51;
        bool selected = desk.course == i || hit(key::FirstCourse + i, left, top, 215, 43);
        block(left, top, 215, 43, selected ? navy : row.enrolled ? light : 0xeaece6);
        label(u(courses[i].name), left + 13, top + 21, 17, selected ? White : text, true, 0, 124);
        label(i < required   ? TEXT("必修")
              : row.enrolled ? TEXT("已选")
                             : TEXT("选修"),
              left + 202, top + 21, 15,
              selected       ? mint
              : row.enrolled ? green
                             : muted,
              false, 1);
    }
    const int id = desk.course;
    const auto& subject = courses[id];
    const auto& row = term.studies.rows[id];
    rule(812, 401, 442);
    label(u(subject.hall), 812, 438, 27, navy, true);
    label(FString::Printf(TEXT("%d 学分"), subject.credits), 1254, 438, 19, green, true, 1);
    label(session(id), 812, 476, 20, muted, true);
    const bool locked = id < required || now.finals() || row.attendance || row.coursework >= 0;
    const bool here = game.SeatedCourse() == id;
    const bool signedIn = term.studies.signedIn(id, now);
    const int other = term.studies.conflict(id);
    const FString explanation =
        !row.enrolled && other >= 0 ? TEXT("与「") + u(courses[other].name) + TEXT("」同一时段")
        : !row.enrolled             ? TEXT("选入课表后，可在这栋楼里签到、答题。")
        : row.submitted()           ? FString::Printf(TEXT("本学期已结课    ·    总评 %d 分"), row.mark(id))
        : now.finals()
            ? (here ? TEXT("打开试卷后逐题作答，交卷即出成绩。") : TEXT("考试须在本楼教室入座。周末可补考。"))
        : signedIn ? TEXT("本周已签到。按 O 练习，或等到下周。")
        : here     ? TEXT("已入座。上课时签到，收起课表按 O 练习。")
                   : TEXT("进入这栋楼，在教室空座旁按 F 坐下。");
    label(explanation, 812, 522, 17, other >= 0 ? coral : muted, false, 0, 442);
    if (row.enrolled && !now.finals())
        label(FString::Printf(TEXT("已签到 %d 周    ·    作业 %s"), row.visits(),
                              row.coursework < 0 ? TEXT("未交")
                                                 : *FString::Printf(TEXT("%d 分"), row.coursework)),
              812, 555, 16, green, true);
    action(key::Route, TEXT("标记入口"), 812, 584, 214, 44);
    action(row.enrolled && !row.submitted() ? key::Wait : -1,
           now.finals() ? TEXT("等到考试")
           : signedIn   ? TEXT("下周这节课")
                        : TEXT("等到上课"),
           1040, 584, 214, 44);
    action(row.enrolled && !locked ? key::Enrol : -1,
           !row.enrolled   ? TEXT("未选")
           : id < required ? TEXT("必修课")
           : locked        ? TEXT("不可退选")
                           : TEXT("退选"),
           812, 638, 147);
    const int cmd = row.enrolled ? key::Attend : now.finals() ? -1 : key::Enrol;
    const auto caption = !row.enrolled     ? (now.finals() ? TEXT("选课已结束") : TEXT("选入课表"))
                         : row.submitted() ? TEXT("查看答卷")
                         : now.finals()    ? (row.paper ? TEXT("继续考试") : TEXT("打开试卷"))
                         : signedIn        ? TEXT("本周已签")
                                           : TEXT("课堂签到");
    action(signedIn ? -1 : cmd, caption, 973, 638, 281, 46, true);
}

void SemesterPage::prompt() {
    bool fresh = desk.pending == key::Renew;
    const bool finals = !now.finals() && desk.target.finals();
    label(fresh    ? TEXT("开始新学期？")
          : finals ? TEXT("进入期末周？")
                   : TEXT("直接等到那天？"),
          648, 230, 36, navy, true, 0.5);
    label(fresh ? TEXT("下一学期  ·  周一 07:42") : game.DeskMessage, 648, 314, 30, green, true, 0.5);
    label(fresh    ? TEXT("保留本学期绩点、校园卡余额、室友关系与社团身份。")
          : finals ? TEXT("进入期末周后无法再选课、签到或改平时分。跳过的课不会补签。")
                   : TEXT("跳过的课不会补签。考试错过后可在期末周的周末补考。"),
          648, 394, 20, text, true, 0.5);
    label(TEXT("跨天会清空当天的餐点、饮品、勤工进度和未完成的社团报名。"), 648, 434, 18, muted, false, 0.5);
    action(key::Back, TEXT("先不跳过"), 384, 510, 247, 57);
    action(key::Confirm, fresh ? TEXT("确认开学") : TEXT("确认快进"), 665, 510, 247, 57, true);
}

void SemesterPage::exam() {
    const int id = desk.paper;
    const auto& row = term.studies.rows[id];
    const auto& topic = courses[id];
    heading(TEXT("期末考试    /    ") + u(topic.name), 72, 163);
    label(u(topic.hall) + TEXT("    ·    ") + session(id), 1224, 163, 18, muted, true, 1);
    rule(72, 202, 1152);
    if (row.submitted()) {
        label(FString::Printf(TEXT("总评  %d 分"), row.mark(id)), 72, 252, 30, green, true);
        label(FString::Printf(TEXT("签到 %d   +   作业 %d   +   卷面 %d"), row.participation(), row.exercises(),
                              row.correct(id) * 20),
              1224, 252, 20, muted, true, 1);
        for (int i = 0; i < 3; ++i) {
            const auto& q = papers[id][i];
            const int answer = row.choice(i);
            const double top = 291 + i * 97;
            block(72, top, 1152, 85, answer == q.right ? light : 0xf6e9de);
            label(FString::Printf(TEXT("%02d"), i + 1), 94, top + 43, 22, answer == q.right ? green : coral,
                  true);
            label(u(q.prompt), 150, top + 26, 19, text, true, 0, 984);
            label(TEXT("你的选择   ") + u(q.options[answer]) + TEXT("        正确答案   ") +
                      u(q.options[q.right]),
                  150, top + 59, 17, answer == q.right ? green : coral);
        }
        action(key::Back, TEXT("收好试卷"), 952, 616, 272, 51, true);
        return;
    }
    const int at = row.answers();
    const auto& q = papers[id][at];
    for (int i = 0; i < 3; ++i)
        block(72 + i * 386, 228, 378, 6, i < at ? green : i == at ? 0xe8ac4a : grid);
    label(FString::Printf(TEXT("第 %d 题   /   共 3 题"), at + 1), 72, 294, 20, green, true);
    label(u(q.prompt), 72, 353, 30, navy, true, 0, 1152);
    for (int i = 0; i < 3; ++i) {
        const int code = key::FirstAnswer + at * 3 + i;
        const double left = 72 + i * 389;
        const bool hot = hit(code, left, 421, 374, 112);
        block(left, 421, 374, 112, hot ? green : light);
        label(FString::FromInt(i + 1), left + 26, 477, 24, hot ? mint : green, true);
        label(u(q.options[i]), left + 81, 477, 23, hot ? White : text, true, 0, 269);
    }
    label(TEXT("提交后直接进入下一题。第三题答完即交卷。"), 72, 636, 18, muted);
    action(key::Back, TEXT("暂离考试"), 984, 609, 240, 52);
}
void SemesterPage::results() {
    const auto report = term.studies.report();
    heading(TEXT("课程成绩"), 42, 146);
    label(TEXT("仅计入已交卷的课程"), 815, 146, 17, muted, false, 1);
    const TCHAR* col[] = {TEXT("课程"), TEXT("学分"), TEXT("签到"), TEXT("作业"),
                          TEXT("卷面"), TEXT("总评"), TEXT("绩点")};
    const double at[] = {66, 305, 398, 492, 578, 672, 766};
    block(42, 184, 773, 46, navy);
    for (int i = 0; i < 7; ++i)
        label(col[i], at[i], 207, 17, White, true, i == 0 ? 0 : 0.5);
    int n = 0;
    for (int id = 0; id < count; ++id) {
        const auto& row = term.studies.rows[id];
        if (!row.enrolled)
            continue;
        const double top = 230 + n * 58;
        const bool hot = hit(key::FirstCourse + id, 42, top, 773, 57);
        const bool selected = desk.course == id;
        block(42, top, 773, 57, selected || hot ? light : 0xfffefa);
        if (selected)
            block(42, top, 5, 57, green);
        const bool done = row.submitted();
        label(u(courses[id].name), at[0], top + 28, 18, text, true);
        label(FString::FromInt(courses[id].credits), at[1], top + 28, 18, text, false, 0.5);
        label(FString::FromInt(row.participation()), at[2], top + 28, 18, text, false, 0.5);
        label(row.coursework < 0 ? TEXT("—") : FString::FromInt(row.exercises()), at[3], top + 28, 18, text,
              false, 0.5);
        if (done) {
            const int mark = row.mark(id);
            const auto tone = mark >= 60 ? green : coral;
            label(FString::FromInt(row.correct(id) * 20), at[4], top + 28, 18, text, false, 0.5);
            label(FString::FromInt(mark), at[5], top + 28, 19, tone, true, 0.5);
            label(FString::Printf(TEXT("%.1f"), Studies::gradeTenths(mark) / 10.0), at[6], top + 28, 18, tone,
                  true, 0.5);
        } else {
            label(row.paper      ? TEXT("答题中")
                  : now.finals() ? TEXT("待考试")
                                 : TEXT("修读中"),
                  at[5], top + 28, 16, muted, true, 0.5);
        }
        rule(42, top + 57, 773);
        ++n;
    }
    label(TEXT("签到 20 分，每周最多 5 分。课堂练习取最高成绩折算为 20 分。期末 3 题共 60 分。"), 42, 610, 16,
          muted, false, 0, 773);
    label(TEXT("60 分起计 1.0 绩点，每多 1 分加 0.1，最高 4.0。未及格的课程计 0。"), 42, 645, 16, muted);
    block(851, 129, 1, 553, grid);
    block(890, 137, 364, 216, navy);
    label(TEXT("本学期加权绩点"), 915, 173, 19, mint, true);
    label(report.taken ? FString::Printf(TEXT("%.2f"), report.gpa()) : TEXT("—"), 913, 244, 61, White, true);
    label(TEXT("/ 4.00"), 1228, 261, 23, 0xb6d8dd, true, 1);
    label(FString::Printf(TEXT("通过 %d / %d 门    ·    获得 %d 学分"), report.passed, report.taken,
                          report.earnedCredits),
          915, 318, 18, White);
    if (term.previous.taken > 0)
        label(FString::Printf(TEXT("上学期   %.2f 绩点  /  %d 学分"), term.previous.gpa(),
                              term.previous.earnedCredits),
              890, 391, 19, green, true);
    else
        label(TEXT("新学期开始后，这里会保留本学期概况。"), 890, 391, 17, muted);
    rule(890, 425, 364);
    const auto& selected = term.studies.rows[desk.course];
    label(selected.enrolled ? u(courses[desk.course].name) : TEXT("点选左侧课程"), 890, 461, 22, navy, true);
    label(selected.submitted() ? TEXT("逐题查看自己的选择和正确答案。")
                               : TEXT("在课表中查看时间，定位考试教室。"),
          890, 500, 17, muted);
    action(selected.submitted() ? key::Review : key::Week,
           selected.submitted() ? TEXT("查看答卷") : TEXT("查看课表"), 890, 538, 364, 51);
    const bool renew = term.canRenew();
    const int cmd = !now.finals()            ? key::Finals
                    : renew                  ? key::Renew
                    : now.day < termDays - 1 ? key::Tomorrow
                                             : -1;
    action(cmd,
           !now.finals() ? TEXT("进入期末周")
           : renew       ? TEXT("开始新学期")
           : cmd < 0     ? TEXT("请先完成补考")
                         : TEXT("明早 07:42"),
           890, 613, 364, 58, true);
}
} // namespace NingliuUI
