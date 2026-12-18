#include "SemesterPage.h"

namespace NingliuUI {
namespace key = nl::desk;
using namespace nl::term;

void SemesterPage::skyline(double left, double top) {
    // The radar sphere and the two stepped wings echo the plaza by the station.
    auto stroke = [&](double x1, double y1, double x2, double y2, uint32 tone, double alpha = 1.0) {
        canvas.line(x + left + x1, y + top + y1, x + left + x2, y + top + y2, tone, 1.5, alpha);
    };
    for (int k = 0; k < 3; ++k) {
        const int r = 70 + k * 15;
        for (int a = 0; a < 68; ++a) {
            const double t = -3.1 + a * 0.043;
            stroke(116 + r * std::cos(t), 105 + r * std::sin(t), 116 + r * std::cos(t + .043),
                   105 + r * std::sin(t + .043), mint, 0.35);
        }
    }
    for (int a = 0; a < 48; ++a) {
        const double t = a * 2 * 3.141592653589793 / 48;
        stroke(116 + 32 * std::cos(t), 73 + 32 * std::sin(t), 116 + 32 * std::cos(t + .131),
               73 + 32 * std::sin(t + .131), gold);
    }
    for (int i = -2; i <= 2; ++i) {
        const double half = std::sqrt(32 * 32 - i * i * 144.0);
        stroke(116 - half, 73 + i * 12, 116 + half, 73 + i * 12, gold, 0.5);
        stroke(116 + i * 12, 73 - half, 116 + i * 12, 73 + half, gold, 0.5);
    }
    for (int i = 0; i < 5; ++i) {
        const double l = left + 46 * i, h = 41 + (2 - std::abs(i - 2)) * 19;
        block(l, top + 191 - h, 45, h, i == 2 ? 0x26897e : 0x1a5968);
        block(l, top + 190 - h, 45, 2, mint);
        for (int j = 0; j < int(h / 14); ++j)
            for (int k = 0; k < 4; ++k)
                block(l + 5 + k * 10, top + 180 - j * 14, 5, 5, (i + j + k) % 7 ? mint : gold, .72);
    }
    block(left + 93, top + 104, 46, 7, mint);
    block(left + 100, top + 188, 30, 3, green);
}

void SemesterPage::wallet() {
    const auto& card = term.card;
    block(42, 135, 525, 237, navy);
    block(42, 135, 525, 6, mint);
    skyline(315, 158);
    label(TEXT("校园一卡通"), 71, 178, 22, White, true);
    label(TEXT("宁六路 219 号  /  学生卡"), 72, 212, 16, mint);
    label(money(card.balance), 69, 273, 47, White, true, 0, 235);
    label(game.Person.Name, 72, 333, 19, mint, true, 0, 211);
    heading(TEXT("收支明细"), 42, 418);
    label(TEXT("最近 6 笔"), 567, 418, 16, muted, false, 1);
    if (card.history.front().kind < 0) {
        rule(42, 452, 525);
        label(TEXT("还没有消费记录。"), 42, 508, 22, text, true);
        label(TEXT("去明德楼旁买份午餐，或接一单配送。"), 42, 549, 18, muted);
    }
    for (int i = 0; i < int(card.history.size()); ++i) {
        const auto& line = card.history[i];
        if (line.kind < 0)
            break;
        const double top = 451 + i * 39;
        rule(42, top, 525);
        label(FString::Printf(TEXT("%02d  %s  %s"), line.day / 7 + 1, UTF8_TO_TCHAR(weekdays[line.day % 7]),
                              *time(line.minute)),
              42, top + 20, 15, muted);
        label(u(line.label()), 219, top + 20, 17, text, true);
        label(FString(line.amount > 0 ? TEXT("+") : TEXT("−")) + money(std::abs(line.amount)), 566, top + 20,
              18, line.amount > 0 ? green : text, true, 1);
    }
    block(609, 124, 1, 558, grid);
    for (int group = 0; group < 2; ++group) {
        const bool food = group == 0;
        const double top = 147 + group * 278;
        const Stop shop = food ? Stop::Dicos : Stop::Coffee;
        const bool arrived = serves(game.CampusStop(), shop);
        heading(food ? TEXT("德克士") : TEXT("瑞幸咖啡"), 651, top);
        label(food ? TEXT("明德楼东侧  ·  蓝伞旁") : TEXT("图书馆南门东侧  ·  红星小屋也可买"), 651, top + 37, 16,
              muted);
        action(arrived ? -1
               : food  ? key::Dicos
                       : key::Coffee,
               arrived ? TEXT("已到店") : TEXT("带我去"), 1113, top - 9, 141, 42);
        for (int k = 0; k < 2; ++k) {
            const int id = group * 2 + k;
            const auto& item = menu[id];
            const double row = top + 66 + k * 73;
            const int held = card.purchases[group];
            const bool inHand = held == id;
            rule(651, row, 603);
            label(u(item.name), 652, row + 34, 20, navy, true);
            label(FString::Printf(TEXT("%s +%d 元"), food ? TEXT("配送") : TEXT("勤工"), item.bonus / 100), 822,
                  row + 34, 16, green);
            label(money(item.cents), 1079, row + 34, 19, navy, true, 1);
            action(held >= 0 ? -1 : key::FirstItem + id,
                   inHand      ? TEXT("已取餐")
                   : held >= 0 ? TEXT("已持有")
                               : TEXT("下单"),
                   1113, row + 12, 141, 44, arrived);
        }
        const auto hint =
            food ? TEXT("下一单配送加钱，交付时自动使用。") : TEXT("今天在图书馆完成勤工后加钱。");
        label(hint, 651, top + 234, 16, muted);
    }
}

void SemesterPage::partTime() {
    const auto& card = term.card;
    const auto& job = card.courier;
    const auto& shift = card.shift;
    heading(TEXT("校内配送"), 42, 146);
    label(TEXT("到店取餐    /    送达结算"), 635, 146, 16, muted, true, 1);
    for (int i = 0; i < orderCount; ++i) {
        const auto& task = orders[i];
        const bool active = i == job.active;
        const double top = 186 + i * 108;
        const bool done = job.finished(i);
        block(42, top, 593, 96, active ? light : 0xfffefa);
        if (active)
            block(42, top, 5, 96, green);
        label(u(task.parcel), 60, top + 28, 20, navy, true);
        label(u(place(task.seller).name) + TEXT("  →  ") + u(place(task.recipient).name), 60, top + 66, 16,
              muted, false, 0, 292);
        label(money(task.pay + (done ? 0 : card.bonus(0))), 467, top + 46, 21, green, true, 1);
        const auto caption = done     ? TEXT("已完成")
                             : active ? (job.picked ? TEXT("送达") : TEXT("取餐"))
                                      : TEXT("接单");
        action(done || (job.busy() && !active) ? -1 : key::FirstOrder + i, caption, 488, top + 24, 128, 47,
               active || !job.busy());
    }
    if (job.busy()) {
        const auto name = u(place(job.goal()).name);
        label((job.picked ? TEXT("送往  ") : TEXT("取餐  ")) + name, 42, 550, 21, navy, true);
        label(FString::Printf(TEXT("剩余 %d 分钟"), job.deadline - now.minute), 635, 550, 19, coral, true, 1);
        label(TEXT("到达后先下车，按 = 交接。地图和菜单内暂停计时。"), 42, 590, 16, muted);
        action(key::ShowOrder, TEXT("带路"), 42, 629, 287, 50, true);
        action(key::CancelOrder, TEXT("取消订单"), 343, 629, 292, 50);
    } else {
        label(TEXT("45 游戏分钟内送到。"), 42, 550, 21, text, true);
        label(TEXT("每天三单，各送一次。当天的餐点只给下一单加钱。"), 42, 591, 17, muted);
        action(key::Wallet, TEXT("去看校园卡"), 42, 629, 246, 50);
    }

    block(677, 128, 1, 553, grid);
    heading(TEXT("图书馆勤工"), 720, 146);
    const bool there = game.School.active() && game.School.library();
    action(there ? -1 : key::Library, there ? TEXT("已在馆内") : TEXT("去图书馆"), 1106, 127, 148, 42);
    label(TEXT("在馆内按索书号从小到大归架，每天一次。"), 720, 203, 18, muted);
    label(TEXT("每次排错少领 1 元，保底 16 元，咖啡加成另算。"), 720, 237, 17, muted);
    block(720, 278, 534, 212, navy);
    for (int i = 0; i < 4; ++i) {
        const bool filed = (shift.sorted & (1 << i)) != 0;
        const int number = shift.shelfNumber(now.day, i);
        const double left = 741 + i * 126, top = 311 + i % 2 * 19;
        const bool hot = !filed && hit(key::FirstBook + i, left, top, 110, 468 - top);
        const uint32 binding[] = {0x9ed5cd, 0xefbc75, 0xabc5e8, 0xf2d69b};
        block(left, top, 110, 468 - top, filed ? 0x2f5f6a : hot ? White : binding[i]);
        block(left + 6, top, 2, 468 - top, navy, 0.18);
        block(left + 16, top + 14, 77, 2, filed ? mint : navy, 0.7);
        label(TEXT("Q"), left + 55, top + 42, 18, filed ? mint : navy, true, 0.5);
        label(FString::FromInt(number), left + 55, top + 75, 28, filed ? mint : navy, true, 0.5);
        label(filed ? TEXT("已归架") : TEXT("归架"), left + 55, 443, 16, filed ? mint : navy, true, 0.5);
    }
    block(733, 468, 506, 4, 0xb5c9b4);
    label(shift.complete() ? TEXT("今天的书已全部归架") : TEXT("本次预计报酬"), 720, 542, 21, text, true);
    label(shift.complete() ? TEXT("已结算") : money(shift.pay() + card.bonus(1)), 1254, 542, 23, green, true,
          1);
    rule(720, 580, 534);
    label(TEXT("校园卡余额"), 720, 633, 18, muted);
    label(money(card.balance), 1254, 630, 30, green, true, 1);
}

void SemesterPage::friends() {
    const int id = desk.roommate;
    const auto& social = term.social;
    const auto& club = clubs[id];
    const auto& person = social.people[id];
    const auto& chat = Societies::message(id, now.day);
    const int score = person.affinity(game.Contacts.entry(id).affinity());
    heading(TEXT("219 宿舍"), 42, 146);
    label(TEXT("按 N 接受室友邀约，也能增进关系"), 679, 146, 16, muted, false, 1);
    for (int i = 0; i < friendCount; ++i) {
        const auto& info = social.people[i];
        const int bond = game.Contacts.entry(i).affinity();
        const int value = info.affinity(bond);
        const double left = 42 + i * 216;
        bool selected = hit(key::FirstFriend + i, left, 188, 204, 112) || id == i;
        block(left, 188, 204, 112, selected ? navy : light);
        label(u(nl::CampusContacts::profile(i).name), left + 16, 216, 22, selected ? White : text, true);
        label(u(info.level(bond)), left + 185, 216, 15, selected ? mint : green, true, 1);
        label(FString::Printf(TEXT("好感    %d / 100"), value), left + 16, 255, 16, selected ? White : text);
        block(left + 16, 279, 172, 5, selected ? 0x50767a : 0xb4cec3);
        block(left + 16, 279, 172 * value / 100.0, 5, selected ? mint : green);
    }
    const bool answered = person.reply >= 0;
    label(TEXT("今天的消息"), 42, 347, 19, navy, true);
    label(u(nl::CampusContacts::profile(id).signature), 679, 347, 16, muted, false, 1);
    block(42, 377, 636, 70, 0xfffefa);
    block(42, 377, 4, 70, green);
    label(u(chat.opening), 63, 411, 20, text);
    if (answered) {
        label(TEXT("你  ·  ") + u(chat.responses[person.reply]), 678, 485, 18, green, true, 1);
        label(u(person.reply == chat.favorite ? chat.warm : chat.reply), 42, 531, 19, text, true);
    } else {
        for (int k = 0; k < 2; ++k)
            action(key::ReplyOne + k, u(chat.responses[k]), 42 + k * 325, 475, 311, 59);
    }
    rule(42, 572, 636);
    label(person.shared ? TEXT("今天已经分享过了。")
                        : TEXT("分享给室友    ·    偏爱") + u(menu[club.favorite].name),
          42, 601, 17, muted);
    for (int k = 0; k < 2; ++k) {
        const int item = term.card.purchases[k];
        const auto title = item < 0 ? (k == 0 ? FString(TEXT("还没有餐点")) : FString(TEXT("还没有饮品")))
                                    : TEXT("送出 ") + u(menu[item].name);
        action(person.shared || item < 0 ? -1 : key::ShareMeal + k, title, 42 + 325 * k, 633, 311);
    }

    block(720, 128, 1, 554, grid);
    heading(TEXT("社团招新"), 761, 146);
    label(person.member ? TEXT("已入社") : TEXT("气象楼南广场"), 1254, 146, 16, green, true, 1);
    block(761, 188, 493, 152, navy);
    label(u(club.title), 786, 228, 28, White, true);
    label(TEXT("今日活动    /    ") + u(club.event), 786, 277, 19, mint, true);
    label(u(club.how), 786, 311, 17, White, false, 0, 441);
    label(FString::Printf(TEXT("已参加 %d 次"), person.attendances), 1254, 228, 15, mint, false, 1, 132);
    label(!person.member      ? TEXT("先去气象楼南广场，在招新点按 = 入社。")
          : person.finished   ? TEXT("今日活动已完成，明天再来。")
          : person.registered ? TEXT("已报名。请在今天结束前完成活动。")
                              : TEXT("报名后亲自完成活动，好感增加 15 点。"),
          761, 386, 18, text, true, 0, 492);
    if (!person.member) {
        action(key::Fair, TEXT("标记招新点"), 761, 427, 235);
        action(key::JoinClub, TEXT("现场加入"), 1010, 427, 244, 46, true);
    } else {
        action(key::Activity, TEXT("标记活动地点"), 761, 427, 235);
        action(person.registered || person.finished ? -1 : key::Register,
               person.finished     ? TEXT("已完成")
               : person.registered ? TEXT("已报名")
                                   : TEXT("报名参加"),
               1010, 427, 244, 46, true);
    }
    rule(761, 518, 493);
    label(TEXT("室友手札"), 761, 557, 22, navy, true);
    label(score < 60 ? TEXT("好感达到 60，室友会留下一封短信。")
                     : u(nl::CampusContacts::profile(id).name) + TEXT("给你留了封信。"),
          761, 599, 17, muted);
    action(score >= 60 ? key::ReadLetter : -1,
           score >= 60 ? TEXT("读信") : FString::Printf(TEXT("还差 %d 点好感"), 60 - score), 761, 633, 493);
}

void SemesterPage::letter() {
    const auto id = desk.roommate;
    block(213, 149, 870, 494, 0xfffefa);
    block(213, 149, 870, 6, green);
    label(TEXT("给  ") + game.Person.Name, 290, 227, 25, navy, true, 0, 713);
    for (int i = 0; i < 5; ++i)
        rule(290, 317 + i * 42, 716);
    paragraph(u(clubs[id].letter), 290, 298, 31);
    label(u(nl::CampusContacts::profile(id).name), 1006, 549, 24, green, true, 1);
    label(u(clubs[id].title), 1006, 587, 17, muted, false, 1);
    action(key::Back, TEXT("收好这封信"), 290, 537, 225, 52);
}
} // namespace NingliuUI
