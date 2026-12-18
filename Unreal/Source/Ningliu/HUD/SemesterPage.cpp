#include "SemesterPage.h"

namespace NingliuUI {
namespace key = nl::desk;

FString SemesterPage::money(int cents) {
    return FString::Printf(TEXT("¥%.2f"), cents / 100.0);
}
FString SemesterPage::time(int minute) {
    return FString::Printf(TEXT("%02d:%02d"), minute / 60, minute % 60);
}
FString SemesterPage::session(int course) {
    const auto& c = nl::term::courses[course];
    return u(nl::term::weekdays[c.weekday]) + TEXT("  ") + time(c.period().start) + TEXT("–") +
           time(c.period().end);
}

void SemesterPage::block(double left, double top, double width, double height, uint32 color, double opacity) {
    canvas.rect(x + left, y + top, width, height, color, opacity);
}
void SemesterPage::rule(double left, double top, double width, uint32 color) {
    block(left, top, width, 1, color);
}
void SemesterPage::label(const FString& value, double left, double top, double size, uint32 color, bool bold,
                         double alignment, double width) {
    canvas.word(value, x + left, y + top, size, color, bold, alignment, 1, false, width);
}
bool SemesterPage::hit(int cmd, double left, double top, double width, double height) {
    return cmd >= 0 && canvas.zone(cmd, x + left, y + top, width, height);
}
void SemesterPage::action(int cmd, const FString& name, double left, double top, double width, double height,
                          bool primary) {
    const bool hot = hit(cmd, left, top, width, height);
    const bool disabled = cmd < 0;
    const uint32 fill = disabled ? 0xeceee9 : hot ? navy : primary ? green : 0xe2eae6;
    block(left, top, width, height, fill);
    if (!primary && !hot && !disabled)
        block(left, top + height - 2, width, 2, 0xb3c8be);
    label(name, left + width * 0.5, top + height * 0.5, 18.2,
          disabled         ? 0x72817c
          : hot || primary ? White
                           : navy,
          true, 0.5, width - 16);
}
void SemesterPage::heading(const FString& title, double left, double top) {
    block(left, top - 10, 5, 20, green);
    label(title, left + 17, top, 23, navy, true);
}
void SemesterPage::paragraph(const FString& value, double left, double top, int columns) {
    const FString punctuation = TEXT("，。！？、”」");
    for (int start = 0; start < value.Len();) {
        int n = FMath::Min(columns, value.Len() - start);
        if (start + n < value.Len() && punctuation.Contains(value.Mid(start + n, 1)))
            ++n;
        label(value.Mid(start, n), left, top, 22);
        top += 42;
        start += n;
    }
}

void SemesterPage::header() {
    block(0, 0, 1296, 99, navy);
    block(0, 0, 8, 99, mint);
    label(TEXT("我的学期"), 40, 36, 32, White, true);
    label(FString::Printf(TEXT("第 %02d 学期    /    第 %02d 周"), term.number, now.week() + 1), 42, 72, 16,
          mint, true);
    const TCHAR* names[] = {TEXT("课表"), TEXT("校园卡"), TEXT("兼职"), TEXT("室友与社团"), TEXT("成绩")};
    const bool modal = desk.pending || desk.letter || desk.paper >= 0;
    for (int i = 0; i < 5; ++i) {
        const double left = 291 + i * 126;
        bool hot = !modal && hit(key::Week + i, left, 0, 126, 99);
        bool selected = int(desk.page) == i;
        if (selected || hot) {
            block(left, 0, 126, 99, 0x204b58);
            block(left, 94, 126, 5, selected ? mint : gold);
        }
        label(FString::FromInt(i + 1), left + 63, 27, 15, selected ? mint : 0xb8d2d4, true, 0.5);
        label(names[i], left + 63, 60, 20, selected ? mint : White, true, 0.5);
    }
    const auto day = u(nl::term::weekdays[now.weekday()]) + TEXT("  ") + game.Clock();
    label(day, 1146, 37, 23, White, true, 1);
    label(game.bSandbox ? TEXT("漫游体验  ·  不写入旅程") : game.Person.Name + TEXT("  ·  主线旅程"), 1146, 71,
          15, mint, false, 1, 198);
    bool back = hit(key::Back, 1181, 22, 81, 55);
    block(1181, 22, 81, 55, back ? green : 0x2a5261);
    label(TEXT("Esc"), 1221, 49, 19, White, true, 0.5);
}

void SemesterPage::footer() {
    rule(42, 704, 1212);
    const TCHAR* tips[] = {TEXT("点击课程可选课、导航或签到。入座后按 O 完成练习。"),
                           TEXT("取餐点当面下单。餐点和饮品可送室友，未用的当日有效。"),
                           TEXT("配送需下车交接。勤工在图书馆内完成，报酬直接进校园卡。"),
                           TEXT("每天可给每位室友回复一次、分享一份。原有邀约的好感也会计入。"),
                           TEXT("按学分加权，只计算已交卷的课程。期末周的周末可以补考。")};
    FString note = tips[int(desk.page)];
    if (desk.paper >= 0)
        note = term.studies.rows[desk.paper].submitted()
                   ? TEXT("答卷已封存，按 Enter 返回。")
                   : TEXT("按 1、2、3 作答。答案提交后不能更改，按 Esc 可暂离。");
    if (desk.letter)
        note = TEXT("按 Enter 收好信。");
    if (!game.DeskMessage.IsEmpty() && !desk.pending)
        note = game.DeskMessage;
    label(note, 42, 735, 17, game.bDeskError ? coral : muted, game.bDeskError, 0, 842);
    label(desk.paper >= 0 || desk.pending || desk.letter
              ? TEXT("Esc   返回")
              : TEXT("A / D    切页      ↑ / ↓    选择      =    收起"),
          1254, 735, 16, muted, true, 1, 340);
}

void SemesterPage::draw() {
    canvas.rect(0, 0, canvas.W, canvas.H, 0x061c28, 0.68);
    block(8, 12, 1296, 768, 0x06131f, 0.39);
    block(0, 0, 1296, 768, paper);
    header();
    if (desk.pending)
        prompt();
    else if (desk.letter)
        letter();
    else if (desk.paper >= 0)
        exam();
    else {
        switch (desk.page) {
            case key::Page::Week:
                weekly();
                courseList();
                break;
            case key::Page::Card:
                wallet();
                break;
            case key::Page::Work:
                partTime();
                break;
            case key::Page::Friends:
                friends();
                break;
            case key::Page::Results:
                results();
                break;
        }
    }
    footer();
}

void FFrame::drawSemester() {
    SemesterPage(*this).draw();
}

void FFrame::drawSemesterHint() {
    using namespace nl::term;
    if (!M->bGuide || page != ENLPage::Play || M->bRide || M->Track.active() || M->Response.current() ||
        M->Flight.flying || M->Line.state.aboard || M->Sim->metro.inside() || M->Sim->metro.live() ||
        M->Bikes.onQuest() || M->Record.pending() || M->Kit.active())
        return;
    const auto& delivery = M->Semester.card.courier;
    const auto here = M->CampusStop();
    FString tip;
    if (M->School.library())
        tip = TEXT("=    图书馆勤工");
    else if (M->SeatedCourse() >= 0)
        tip = M->AcademicTime().finals() ? TEXT("=    期末考试") : TEXT("=    选课与签到");
    else if (delivery.busy()) {
        const auto target = delivery.goal();
        const int left = delivery.deadline - int(M->CurrentTime());
        if (here == target)
            tip = delivery.picked ? TEXT("=    交给收餐人") : TEXT("=    取餐");
        else
            tip = FString::Printf(TEXT("%s   %d 分钟   ="), UTF8_TO_TCHAR(place(target).name),
                                  FMath::Max(0, left));
    } else if (here == Stop::Dicos || here == Stop::Coffee)
        tip = here == Stop::Dicos ? TEXT("=    德克士  /  瑞幸") : TEXT("=    瑞幸取餐台");
    else if (here == Stop::Square && (roam || M->StoryLive()))
        tip = TEXT("=    社团招新");
    if (tip.IsEmpty())
        return;
    rect(W - 278, 102, 239, 42, BlueBlack, 0.89);
    rect(W - 278, 102, 4, 42, Ice);
    word(tip, W - 158, 123, 16, Ice, true, 0.5, 1, false, 217);
}
} // namespace NingliuUI
