#pragma once
#include "WeatherObservation.h"
#include <array>

namespace nl::story {
// Before the photograph the original journey owns the ticket, station and
// appointment state. This continuation starts only after the shutter fires.
enum class Beat : int {
    Keys,
    Frame,
    Dinner,
    Table,
    Lights,
    Lesson,
    Air,
    Shelf,
    Report,
    Copy,
    Proof,
    Title,
    Reunion,
    Published,
    Count
};
enum class Vote : int {
    Track,
    Library
};

struct Card {
    const char* title;
    const char* task;
    const char* who;
    const char* message;
    const char* guide;
};

inline constexpr Card chapters[] = {
    {"四把钥匙", "去沁园 22 栋挑个床位", "小岑",
     "我一口气领了四把钥匙，走起路来像挂了一串铃。你先挑，靠窗还是靠门？",
     "从南边的正门进去，走近四张床中的一张，按 F 放下行李。"},
    {"留一张在桌上", "把合影立在自己桌上", "阿沐",
     "刚才拍的合影里有一半是天。我特意留的，以后每天的天都能填在这张照片旁边。",
     "回到你选的床位旁，按 F 摆好相框，再给照片选一句题字。"},
    {"最后一碗", "到中苑老食堂打饭", "阿砚", "我们在老食堂靠窗那桌。你路上慢点儿，别把第一顿晚饭吃成百米冲刺。",
     "从食堂东门进，走到三个亮着灯的窗口之一，按 F 点餐。"},
    {"明天的版面", "端上餐盘找室友", "小岑",
     "刚才群里有人问，明天操场风大不大。要不咱们办份小报？首期就印四张。",
     "到食堂窗边木桌旁按 F 坐下，选一位室友一起跑外勤，路线会随之改变。"},
    {"熄灯之前", "回沁园 22 栋休息", "阿沐", "我把空白的报头贴在桌边了。你把第一行留给明早的天空，好不好？",
     "在自己的床位按 F，确认休息到次日 07:42。室友会一直等你。"},
    {"晒热的温度计", "在明德楼听一节天气课", "阿砚",
     "同一根温度计，放在窗台和树荫下会差多少？我猜错了。第一排给你占了个座。",
     "进明德楼后走到教室座位旁按 F。坐下按 O 完成三题，答错也能听解析。"},
    {"第一行数字", "读明德楼南侧的百叶箱", "阿沐",
     "铅笔给你。先记时刻，过一会儿回来看，才能分清哪一行是哪一阵风。",
     "在明德楼南侧观测点按 O、回车，读温度计后提交。可以使用笔记中的旧记录。"},
    {"借来的纸边", "去图书馆翻到第二页", "阿砚",
     "纸张刚好够四份，可我把排版的草图夹进书里了。你翻开一册，我告诉你藏在哪一页。",
     "进入图书馆按 G，选一本书并翻到第二页。以前读完的书也会记入。"},
    {"两条回程路", "完成约好的第二次观测", "小岑", "你的那条线上，风和雨谁先到？我拿着秒表在这里等。",
     "在目标处按 O、回车完成观测。临时想换一条路线，可以在小报里换。"},
    {"排字台", "核对小报上的气温", "阿沐",
     "铅字滚到桌下，捡回来多了两个数。对照你在明德楼写的那一行，找出原来的读数。",
     "打开小报，根据左侧原始笔记选出气温。"},
    {"第二次校对", "核对外勤记录", "阿砚", "我正好把校样摊开了。再对一遍，别把一阵风写反，也别把雨强写成雨量。",
     "比较第二条观测记录。风向记来处，雨量记指定时段的推算值。"},
    {"报头留白", "给创刊号起名", "小岑", "我写了三份报头。分数和名次都空着，那两格我想拿来签咱们四个人的名字。",
     "选一个标题，它会和照片题字、这次路线一起留在你的创刊号上。"},
    {"再到白球下", "带上校样回到气象楼南广场", "阿沐",
     "我还站在昨天你按下快门的地方。这次我们站到你这边，一起看完第一份小报。",
     "回到最初合影的位置，在室友身边按 F，分出四份创刊号。"},
    {"给明天的风", "创刊号已送到每个人手里", "阿砚",
     "纸边不太齐。四张叠在一起，刚好拼成昨天的那片天。给你留的这张，记得带走。",
     "创刊号会随旅程保存。按 B 可随时翻看，也能重看片尾，或继续在校园里生活。"}};
inline constexpr int steps = int(Beat::Count);
static_assert(int(sizeof(chapters) / sizeof(Card)) == steps);
inline constexpr const char* beds[] = {"窗边左床", "窗边右床", "门边左床", "门边右床"};
inline constexpr const char* dishes[] = {"番茄鸡蛋面", "青菜盖浇饭", "金汤小馄饨"};
inline constexpr const char* captions[] = {"四个人，五个脑袋", "把天留在上面", "从这一站开始"};
inline constexpr const char* titles[] = {"给明天的风", "四人份的天空", "宁六路来信"};
inline constexpr const char* signs[] = {"小岑的跑道", "阿砚的书签"};

struct Evidence {
    bool learned = false;
    int read = -1;
    WeatherReading thermometer{}, outside{};
};

struct Issue {
    Beat beat = Beat::Keys;
    int bed = -1, caption = -1, meal = -1, route = -1, book = -1, title = -1, publishedAt = -1;
    WeatherReading heat{}, field{};
    int fixes = 0;

    const Card& chapter() const { return chapters[int(beat)]; }

    bool after(Beat b) const { return int(beat) > int(b); }

    bool done() const { return beat == Beat::Published; }

    bool editing() const { return beat >= Beat::Copy && beat <= Beat::Title; }

    bool rain() const { return route == int(Vote::Library); }

    int station() const { return rain() ? 4 : 5; }

    int sampleSite() const { return beat == Beat::Air ? 3 : beat == Beat::Report ? station() : -1; }

    const char* task() const {
        if (beat == Beat::Report)
            return rain() ? "去图书馆东南推算十分钟雨量" : "去中苑主田径场辨认风向";
        return chapter().task;
    }

    const char* speaker() const { return beat == Beat::Report && rain() ? "阿砚" : chapter().who; }

    const char* text() const {
        if (beat != Beat::Report)
            return chapter().message;
        return rain() ? "书签塞进了塑封袋，雨落上去有声儿。来图书馆东南边，算算按现在的雨强，十分钟能积多少水。"
                      : "我刚跑到直道尽头，号码布就被风掀起了一个角。过来看看，这阵风是打哪儿来的？";
    }

    int keyValue() const {
        if (beat == Beat::Copy)
            return heat.air10;
        return rain() ? field.rain10(10) : field.direction;
    }

    int correct() const {
        return (keyValue() + bed + meal + (beat == Beat::Copy ? heat.minute : field.minute) + 3) % 3;
    }

    int option(int i) const {
        if (beat != Beat::Copy && beat != Beat::Proof)
            return -1;
        const int key = keyValue();
        const int slot = (i - correct() + 3) % 3;
        if (!slot)
            return key;
        if (beat == Beat::Proof && !rain())
            return (key + (slot == 1 ? 4 : 2)) % 8;
        const int delta = slot == 1 ? (beat == Beat::Copy ? 7 : 3) : (beat == Beat::Copy ? 14 : 6);
        const int maxKey = beat == Beat::Copy ? 340 : 60;
        return key + delta > maxKey ? key - delta : key + delta;
    }

    bool choose(int i) {
        if (i < 0 || i >= (beat == Beat::Keys ? 4 : beat == Beat::Table ? 2 : 3))
            return false;
        switch (beat) {
            case Beat::Keys:
                bed = i;
                break;
            case Beat::Frame:
                caption = i;
                break;
            case Beat::Dinner:
                meal = i;
                break;
            case Beat::Table:
                route = i;
                break;
            case Beat::Copy:
            case Beat::Proof:
                if (i != correct()) {
                    if (fixes < 999)
                        ++fixes;
                    return false;
                }
                break;
            case Beat::Title:
                title = i;
                break;
            default:
                return false;
        }
        advance();
        return true;
    }

    bool changeRoute() {
        if (beat != Beat::Report)
            return false;
        route = 1 - route;
        return true;
    }

    bool wake(int bunk) {
        if (beat != Beat::Lights || bed != bunk)
            return false;
        advance();
        return true;
    }

    // Carry legitimate earlier work forward, then freeze BOTH samples. Later
    // visits and subsequent changes to the clock can never rewrite an issue.
    bool gather(const Evidence& e) {
        const Beat initial = beat;
        if (beat == Beat::Lesson && e.learned)
            advance();
        if (beat == Beat::Air && e.thermometer.valid()) {
            heat = e.thermometer;
            advance();
        }
        if (beat == Beat::Shelf && e.read >= 0 && e.read < 14) {
            book = e.read;
            advance();
        }
        if (beat == Beat::Report && e.outside.valid()) {
            field = e.outside;
            advance();
        }
        return initial != beat;
    }

    bool handOut(int minute) {
        if (beat != Beat::Reunion || minute < 0 || minute >= 1440)
            return false;
        publishedAt = minute;
        advance();
        return true;
    }

    bool valid() const {
        auto chosen = [&](Beat step, int slot, int n) {
            return after(step) ? slot >= 0 && slot < n : slot == -1;
        };
        if (beat < Beat::Keys || beat >= Beat::Count)
            return false;
        return chosen(Beat::Keys, bed, 4) && chosen(Beat::Frame, caption, 3) && chosen(Beat::Dinner, meal, 3) &&
               chosen(Beat::Table, route, 2) && chosen(Beat::Shelf, book, 14) &&
               chosen(Beat::Title, title, 3) && chosen(Beat::Reunion, publishedAt, 1440) &&
               (after(Beat::Air) ? heat.valid() : heat.empty()) &&
               (after(Beat::Report) ? field.valid() : field.empty()) && fixes >= 0 && fixes <= 999 &&
               (fixes == 0 || beat >= Beat::Copy);
    }

    using Row = std::array<int, 22>;

    Row save() const {
        return {1,
                int(beat),
                bed,
                caption,
                meal,
                route,
                book,
                title,
                publishedAt,
                fixes,
                heat.minute,
                heat.direction,
                heat.speed10,
                heat.air10,
                heat.rain100,
                heat.cloud8,
                field.minute,
                field.direction,
                field.speed10,
                field.air10,
                field.rain100,
                field.cloud8};
    }

    bool load(const Row& row) {
        if (row[0] != 1 || row[1] < 0 || row[1] >= steps)
            return false;
        Issue v;
        v.beat = Beat(row[1]);
        v.bed = row[2];
        v.caption = row[3];
        v.meal = row[4];
        v.route = row[5];
        v.book = row[6];
        v.title = row[7];
        v.publishedAt = row[8];
        v.fixes = row[9];
        v.heat = {row[10], row[11], row[12], row[13], row[14], row[15]};
        v.field = {row[16], row[17], row[18], row[19], row[20], row[21]};
        if (!v.valid())
            return false;
        *this = v;
        return true;
    }

private:
    void advance() { beat = Beat(int(beat) + 1); }
};
} // namespace nl::story
