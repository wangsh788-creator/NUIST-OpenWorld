#include "NingliuMode.h"

namespace key = nl::desk;

void ANingliuMode::WorkAtDesk(int code) {
    using namespace nl::term;
    const auto here = CampusStop();
    const auto now = AcademicTime();
    auto& card = Semester.card;
    const auto payday = [&] {
        const auto& line = card.history.front();
        SaveSemester(
            FString::Printf(TEXT("%s  ·  已到账 %.2f 元"), UTF8_TO_TCHAR(line.label()), line.amount / 100.0));
    };

    if (Desk.page == key::Page::Card) {
        if (code == key::Dicos || code == key::Coffee)
            return MarkDestination(code == key::Dicos ? Stop::Dicos : Stop::Coffee);
        const int item = code - key::FirstItem;
        switch (card.buy(item, now, here)) {
            case Payment::Paid:
                return SaveSemester(FString::Printf(TEXT("已取到%s  ·  扣款 %.2f 元。也可以送给室友。"),
                                                    UTF8_TO_TCHAR(menu[item].name), menu[item].cents / 100.0));
            case Payment::Insufficient:
                return DeskNote(TEXT("余额不足。打开「兼职」可以接配送单或去图书馆勤工。"), true);
            case Payment::AlreadyBought:
                return DeskNote(TEXT("这份还在手上。可分享给室友，或先用掉当日加成。"), true);
            case Payment::WrongStore:
                return DeskNote(FString::Printf(TEXT("请先步行到%s，再按 = 点单取餐。"),
                                                UTF8_TO_TCHAR(place(menu[item].store).name)),
                                true);
            default:
                return;
        }
    }

    if (code == key::ShowOrder && card.courier.busy())
        return MarkDestination(card.courier.goal());
    if (code == key::CancelOrder && card.courier.busy()) {
        card.courier.cancel();
        return SaveSemester(TEXT("订单已取消，未扣费。"));
    }
    if (code == key::Library)
        return MarkDestination(Stop::Library);
    if (code >= key::FirstOrder && code < key::FirstOrder + orderCount) {
        switch (card.deliver(code - key::FirstOrder, now, here)) {
            case Delivery::Accepted:
                return SaveSemester(TEXT("已接单。点击「带路」去取餐，45 游戏分钟内送达。"));
            case Delivery::Collected:
                return SaveSemester(TEXT("已取餐。点击「带路」前往收餐点。"));
            case Delivery::Delivered:
                return payday();
            case Delivery::TooLate:
                return DeskNote(TEXT("今天的配送已结束，明早再来。"), true);
            case Delivery::WrongStop:
                return DeskNote(FString::Printf(TEXT("请下车步行到%s，再按 = 继续。"),
                                                UTF8_TO_TCHAR(place(card.courier.goal()).name)),
                                true);
            case Delivery::Busy:
                return DeskNote(TEXT("请先完成手上的配送。"), true);
            case Delivery::Expired:
                return SaveSemester(TEXT("这单超时了，可以重新接单。"));
            case Delivery::Full:
                return DeskNote(TEXT("余额已到上限，消费后再结算。"), true);
            case Delivery::Done:
                return DeskNote(TEXT("今天这一单已经送达。"));
            default:
                return;
        }
    }
    if (code >= key::FirstBook && code < key::FirstBook + 4) {
        switch (card.sort(code - key::FirstBook, now, School.active() && School.library())) {
            case Shelving::Finished:
                return payday();
            case Shelving::Sorted:
                return SaveSemester(TEXT("这本排对了，继续找余下最小的编号。"));
            case Shelving::Wrong:
                return SaveSemester(TEXT("还有更小的编号。每次排错少领 1 元，最多扣 4 元。"));
            case Shelving::Closed:
                return DeskNote(TEXT("先到图书馆，进楼后按 = 开始整理。"), true);
            case Shelving::Full:
                return DeskNote(TEXT("余额已到上限，消费后再结算。"), true);
            default:
                return;
        }
    }
}

void ANingliuMode::FriendsAtDesk(int code) {
    using namespace nl::term;
    if (code >= key::FirstFriend && code < key::FirstFriend + friendCount) {
        Desk.roommate = code - key::FirstFriend;
        return;
    }
    const int id = Desk.roommate;
    auto& social = Semester.social;
    const auto& person = social.people[id];
    const int meetings = Contacts.entry(id).affinity();
    const int previous = person.affinity(meetings);
    const auto result = [&](const FString& text) {
        const int gained = person.affinity(meetings) - previous;
        SaveSemester(gained > 0 ? text + FString::Printf(TEXT("    ·    好感 +%d"), gained) : text);
    };
    if (code == key::Fair)
        return MarkDestination(Stop::Square);
    if (code == key::Activity)
        return MarkDestination(clubs[id].target);
    if (code == key::JoinClub) {
        if (social.join(id, CampusStop()))
            return result(TEXT("入社成功。现在可以报名参加今天的活动。"));
        return DeskNote(TEXT("请步行到气象楼南广场的招新点，按 = 加入社团。"), true);
    }
    if (code == key::Register && social.signUp(id))
        return SaveSemester(TEXT("已报名，今天完成活动即可。") + FString(UTF8_TO_TCHAR(clubs[id].how)));
    if (code == key::ReplyOne || code == key::ReplyTwo) {
        if (social.chat(id, Semester.day, code - key::ReplyOne))
            return result(TEXT("已回复。明天还会有新消息。"));
        return;
    }
    if (code == key::ShareMeal || code == key::ShareDrink) {
        if (social.share(id, code - key::ShareMeal, Semester.card))
            return result(TEXT("对方收下了。今天的这份加成也送出去了。"));
        return DeskNote(person.shared ? TEXT("今天已经送给这位室友一份了。")
                                      : TEXT("先用校园卡买一份，才能和室友分享。"),
                        true);
    }
    if (code == key::ReadLetter && previous >= 60)
        Desk.letter = true;
}
