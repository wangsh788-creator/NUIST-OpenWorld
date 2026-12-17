#pragma once
#include "Input/CampusCommands.h"
#include "PostureState.h"

namespace nl {
struct PostureLabel {
    const char* title;
    const char* clue;
    const char* story;
};

inline constexpr PostureLabel postureLabel(int mode) {
    switch (mode) {
        case 1:
            return {"下蹲", "Ctrl   /   蹲下或起身", "放低视线，贴近草尖看一场小雨。"};
        case 2:
            return {"趴下", "逗号键   /   趴下或起身", "沿着跑道慢慢爬，换个角度看校园。"};
        case 3:
            return {"挥手", "室友合影时保留", "远远看见室友，先挥挥手打个招呼。"};
        case 4:
            return {"坐地", "WASD   /   起身再走", "找片树荫，听一会儿风穿过树梢。"};
        case 5:
            return {"伸懒腰", "WASD   /   收起动作", "下课铃响了，站起来舒展一下。"};
        case 6:
            return {"比耶", "室友合影时保留", "三、二、一。把今天留在合影里。"};
        case 7:
            return {"望天", "WASD   /   收起动作", "慢一点，看看云正往哪栋楼飘。"};
        default:
            return {"站立", "空格   /   收起当前动作", "站稳脚步，下一站想去哪里？"};
    }
}

inline constexpr const char* postureReason(PostureAccess access) {
    switch (access) {
        case PostureAccess::NoHeadroom:
            return "头顶空间不足，先退到开阔处。";
        case PostureAccess::NoSpace:
            return "周围空间不足，换个地方或转身再试。";
        case PostureAccess::Uneven:
            return "请先走到平坦的楼层。";
        case PostureAccess::Busy:
            return "请先结束当前活动，在平地上站稳。";
        default:
            return "";
    }
}

struct PostureMenu {
    int cursor = 0;

    static constexpr int option(int code) {
        return code >= nl::ui::FirstPose && code <= nl::ui::LastPose ? code - nl::ui::FirstPose : -1;
    }

    static constexpr int toggle(int currentTarget, int mode) { return currentTarget == mode ? 0 : mode; }

    void open(int mode) { cursor = mode >= 0 && mode <= 7 ? mode : 0; }

    void hover(int code) {
        if (option(code) >= 0)
            cursor = option(code);
    }

    void navigate(int code) {
        if (code == nl::ui::PoseLeft || code == nl::ui::PoseRight)
            cursor ^= 1;
        if (code == nl::ui::PoseUp || code == nl::ui::PoseDown)
            cursor = (cursor + (code == nl::ui::PoseUp ? 6 : 2)) % 8;
    }
};
} // namespace nl
