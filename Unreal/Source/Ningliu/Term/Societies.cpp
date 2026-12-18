#include "Societies.h"

#include <algorithm>

namespace nl::term {
namespace {
constexpr Conversation conversations[][3] = {{{"旧报纸还有一大摞。能做点什么？",
                                               {"折成一套书夹", "送去回收"},
                                               0,
                                               "好，头版那一张留给你。",
                                               "行，我先挑两张留着。"},
                                              {"图书馆南边的位置，下午有点晒。",
                                               {"那就回宿舍", "帮你占个靠里座"},
                                               1,
                                               "我带两本书来，咱们换着看。",
                                               "先看完手里这一页。"},
                                              {"有张借书条落在咱们桌上，没写名字。",
                                               {"问问值班老师", "先放着吧"},
                                               0,
                                               "找到了！师姐正回来找呢。",
                                               "我把它压在笔袋下面。"}},
                                             {{"最后一圈怎么总感觉特别长？",
                                               {"少跑一圈吧", "我陪你跑最后一圈"},
                                               1,
                                               "成交！先说好，不许偷偷加速。",
                                               "今天还是想把它跑完。"},
                                              {"鞋带又松了，等我一下。",
                                               {"慢慢来，我等你", "我先去终点"},
                                               0,
                                               "这回打个双结。走，一起出发。",
                                               "好，终点碰面。"},
                                              {"今晚球场缺个人。你来不来？",
                                               {"今天想歇一歇", "我给你传球"},
                                               1,
                                               "记得往左边传，我从那边切进去。",
                                               "那我带瓶水给你。"}},
                                             {{"今天的云像不像一只躺着的猫？",
                                               {"尾巴还在动", "我没抬头看"},
                                               0,
                                               "快看，刚才还在的耳朵散了。",
                                               "下回我拍下来发你。"},
                                              {"风向标在楼边打转，怎么办？",
                                               {"先拍下来", "换去广场再看看"},
                                               1,
                                               "我带记录本，你来读方向。",
                                               "也好，回屋再慢放。"},
                                              {"昨天的晚霞漏拍了，真可惜。",
                                               {"今晚一起早点去", "网上也有照片"},
                                               0,
                                               "就约在那颗白球下面。",
                                               "那我去问问同学。"}}};
static_assert(std::size(conversations) == friendCount);

void add(Friendship& f, int points) {
    f.extra = std::min(100, f.extra + points);
}
} // namespace

int Friendship::affinity(int invitations) const {
    return std::min(100, extra + std::clamp(invitations, 0, 100));
}

const char* Friendship::level(int invitations) const {
    int value = affinity(invitations);
    return value >= 90 ? "挚友" : value >= 60 ? "知己" : value >= 30 ? "合拍" : "新室友";
}

const Conversation& Societies::message(int id, int day) {
    return conversations[person(id) ? id : 0][day >= 0 ? day % 3 : 0];
}

bool Societies::chat(int id, int day, int choice) {
    if (!person(id) || choice < 0 || choice > 1 || day < 0 || day >= termDays || people[id].reply >= 0)
        return false;
    auto& row = people[id];
    row.reply = choice;
    add(row, choice == message(id, day).favorite ? 6 : 2);
    return true;
}

bool Societies::share(int id, int category, CampusCard& card) {
    if (!person(id) || category < 0 || category > 1 || !card.bonus(category) || people[id].shared)
        return false;
    auto& row = people[id];
    int& item = card.purchases[category];
    add(row, item == clubs[id].favorite ? 12 : 8);
    item = -1;
    row.shared = true;
    return true;
}

bool Societies::join(int id, Stop here) {
    if (!person(id) || here != Stop::Square || people[id].member)
        return false;
    auto& row = people[id];
    row.member = true;
    add(row, 5);
    return true;
}

bool Societies::signUp(int id) {
    if (!person(id))
        return false;
    auto& row = people[id];
    if (!row.member || row.registered || row.finished)
        return false;
    row.registered = true;
    return true;
}

bool Societies::finish(int id) {
    if (!person(id) || !people[id].registered)
        return false;
    auto& row = people[id];
    row.registered = false;
    row.finished = true;
    ++row.attendances;
    add(row, 15);
    return true;
}

void Societies::newDay() {
    for (auto& row : people) {
        row.reply = -1;
        row.shared = row.finished = row.registered = false;
    }
}

bool Societies::valid() const {
    for (const auto& f : people) {
        if (f.extra < 0 || f.extra > 100 || f.attendances < 0 || f.attendances > termDays * maxTerms ||
            f.reply < -1 || f.reply > 1)
            return false;
        if (!f.member && (f.finished || f.registered || f.attendances))
            return false;
        if ((f.finished && (f.registered || !f.attendances)) || (f.member && f.extra < 5))
            return false;
    }
    return true;
}
} // namespace nl::term
