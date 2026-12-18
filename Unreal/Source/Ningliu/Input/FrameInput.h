#pragma once
#include "CampusSim.h"
#include "CampusCommands.h"
#include "InputCoreTypes.h"
#include "Templates/Function.h"

// 引用本帧的按键查询，包含关闭手册后等待松键的判断。不要跨帧保存。
struct FNLInputFrame {
    TFunctionRef<bool(FKey)> press, hold;
    TFunctionRef<double(FKey, FKey)> axis;
    bool shiftHeld, confirm, back, up, down, prev, next;
    int scroll;
    bool click;

    int kitShortcut() const {
        const FKey keys[] = {EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine, EKeys::Hyphen};
        for (int j = 0; j < 5; ++j)
            if (press(keys[j]) || (j == 4 && press(EKeys::Subtract)))
                return nl::ui::FirstKit + j + 1;
        return -1;
    }

    int bagShortcut() const {
        if (press(EKeys::F4) && !hold(EKeys::LeftAlt) && !hold(EKeys::RightAlt))
            return nl::ui::QuickStow;
        if (press(EKeys::F7))
            return nl::ui::QuickCarry;
        if (press(EKeys::F8))
            return nl::ui::QuickCycle;
        return -1;
    }

    // 集章册和图书目录都是两列。左右只在同行切换，不能跳到下一行。
    int twoColumnStep(int index) const {
        if (prev || next)
            return (index & 1) ? -1 : 1;
        if (up || down)
            return up ? -2 : 2;
        return -scroll;
    }

    void movement(nl::Commands& cmd, double yaw) const {
        cmd.throttle = axis(EKeys::W, EKeys::S);
        cmd.steer = axis(EKeys::D, EKeys::A);
        cmd.sprint = shiftHeld;
        cmd.view = yaw;
    }
};
