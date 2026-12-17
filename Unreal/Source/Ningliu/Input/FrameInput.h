#pragma once
#include "CampusSim.h"
#include "InputCoreTypes.h"
#include "Templates/Function.h"

// 引用本帧的按键查询，包含关闭手册后等待松键的判断。不要跨帧保存。
struct FNLInputFrame {
    TFunctionRef<bool(FKey)> press, hold;
    TFunctionRef<double(FKey, FKey)> axis;
    bool shiftHeld, confirm, back, up, down, prev, next;
    int scroll;
    bool click;

    void movement(nl::Commands& cmd, double yaw) const {
        cmd.throttle = axis(EKeys::W, EKeys::S);
        cmd.steer = axis(EKeys::D, EKeys::A);
        cmd.sprint = shiftHeld;
        cmd.view = yaw;
    }
};
