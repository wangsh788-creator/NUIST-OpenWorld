#pragma once
#include "CampusCard.h"

namespace nl::term {
struct Conversation {
    const char* opening;
    const char* responses[2];
    int favorite;
    const char* warm;
    const char* reply;
};

struct Club {
    const char* title;
    const char* event;
    const char* how;
    Stop target;
    int favorite;
    const char* letter;
};

// Keep the same order as CampusContacts. Club activities are completed by
// the reader, track timer or observation log, not by dismissing a dialogue.
inline constexpr Club clubs[] = {
    {"折页读书会", "交换一页", "在图书馆按 G 选书，翻到第二页", Stop::Library, 3,
     "你上次夹错的那页，我读了三遍。以后借书记得留一个折角，我就从那里开始看。"},
    {"追风跑团", "四百米接力", "到中苑主田径场按 H，跑完一圈", Stop::Track, 1,
     "我记不住上周究竟跑了几秒，倒是记得你在最后一个弯道喊我名字。明天还在起点见。"},
    {"天际观测社", "留一份天气", "在任意观测点按 O，完成一次观测", Stop::Wind, 2,
     "气象楼的白球在照片里总是歪的。拍第五张时我才想通，每回都是我往你那边靠了一点。"}};
inline constexpr int friendCount = int(std::size(clubs));
constexpr bool person(int id) {
    return id >= 0 && id < friendCount;
}

struct Friendship {
    int extra = 0, attendances = 0, reply = -1;
    bool member = false, registered = false, finished = false, shared = false;
    int affinity(int invitations) const;
    const char* level(int invitations) const;
};

struct Societies {
    std::array<Friendship, friendCount> people{};
    static const Conversation& message(int id, int day);
    bool chat(int id, int day, int choice);
    bool share(int id, int category, CampusCard& card);
    bool join(int id, Stop here);
    bool signUp(int id);
    bool finish(int id);
    void newDay();
    bool valid() const;
};
} // namespace nl::term
