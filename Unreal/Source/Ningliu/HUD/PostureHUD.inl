if (page == ENLPage::Postures) {
    const double l = C - 557.0, t = Y - 331.0, a = l + 30.0, b = l + 540.0;
    const int selected = M->PoseMenu.cursor, active = M->Sim->posture.goal();
    const auto entry = nl::postureLabel(selected);
    const auto status = M->PostureStatus(selected);
    const bool same = selected == active;
    const bool ready = status == nl::PostureAccess::Ready || same;
    auto poseWord = [&](const FString& text, double u, double v, double size, uint32 tint, double maxWidth,
                        bool strong = false, double anchor = 0.0) {
        word(text, u, v, size, tint, strong, anchor, 1.0, false, maxWidth);
    };
#include "PostureArt.inl"
    rect(0.0, 0.0, W, H, BlueBlack, 0.57);
    rect(l + 8.0, t + 11.0, 1114.0, 662.0, BlueBlack, 0.36);
    rect(l, t, 1114.0, 662.0, BlueBlack, 0.984);
    rect(l, t, 1114.0, 4.0, Ice);
    rect(a, t + 28.0, 5.0, 34.0, Sun);
    poseWord(TEXT("日常动作"), a + 20.0, t + 44.0, 31.0, Ivory, 166.0, true);
    poseWord(TEXT("校园生活"), a + 180.0, t + 48.0, 18.0, Ice, 102.0, true);
    poseWord(TEXT("当前"), b, t + 46.0, 18.0, Pale, 45.0);
    poseWord(UTF8_TO_TCHAR(nl::postureLabel(active).title), b + 55.0, t + 45.0, 21.0, Amber, 138.0, true);
    const bool leave = zone(nl::ui::ClosePostures, l + 941.0, t + 21.0, 143.0, 49.0);
    rect(l + 941.0, t + 21.0, 143.0, 49.0, leave ? Ice : Deep);
    poseWord(TEXT("返回   Esc"), l + 1012.5, t + 45.0, 19.0, leave ? Ink : Ivory, 129.0, true, 0.5);
    poseLandscape(a, t + 89.0, selected);
    rect(a, t + 414.0, 488.0, 132.0, Deep);
    rect(a, t + 414.0, 5.0, 132.0, ready ? Ice : Sun);
    poseWord(UTF8_TO_TCHAR(entry.title), a + 21.0, t + 451.0, 30.0, Ivory, 202.0, true);
    poseWord(UTF8_TO_TCHAR(entry.clue), a + 468.0, t + 454.0, 17.0, Amber, 239.0, true, 1.0);
    poseWord(UTF8_TO_TCHAR(entry.story), a + 21.0, t + 508.0, 21.0, Pale, 450.0);
    for (int i = 0; i < 8; ++i) {
        const int code = nl::ui::FirstPose + i;
        const double x = b + (i % 2) * 278.0, y = t + 89.0 + (i / 2) * 117.0;
        const bool hot = zone(code, x, y, 266.0, 106.0);
        const bool focus = selected == i, here = active == i;
        const bool available = here || M->PostureStatus(i) == nl::PostureAccess::Ready;
        const uint32 fill = focus ? (available ? Ice : Amber) : hot ? 0x214557 : Deep;
        const uint32 text = focus ? Ink : available ? Ivory : Pale;
        const uint32 accent = focus ? Ink : available ? Ice : Amber;
        rect(x, y, 266.0, 106.0, fill, focus || available ? 1.0 : 0.76);
        if (focus)
            rect(x, y, 5.0, 106.0, available ? Ivory : Sun);
        rect(x + 13.0, y + 13.0, 74.0, 80.0, focus ? Ivory : BlueBlack, focus ? 0.25 : 0.49);
        poseFigure(i, x + 50.0, y + 80.0, 0.50, true, accent);
        if (i == 1 || i == 2 || i == 4)
            line(x + 23.0, y + 83.0, x + 77.0, y + 83.0, accent, 1.6, 0.67);
        poseWord(UTF8_TO_TCHAR(nl::postureLabel(i).title), x + 101.0, y + 37.0, 24.0, text, 112.0, true);
        const auto detail = here         ? TEXT("使用中")
                            : !available ? TEXT("空间受限")
                            : i == 0     ? TEXT("恢复行走")
                            : i <= 2     ? TEXT("可以移动")
                            : i == 4     ? TEXT("原地休息")
                                         : TEXT("拍照动作");
        poseWord(detail, x + 101.0, y + 73.0, 17.0, accent, 149.0, here);
        rect(x + 222.0, y + 13.0, 31.0, 31.0, focus ? Ink : BlueBlack, focus ? 0.92 : 0.67);
        poseWord(FString::FromInt(i), x + 237.5, y + 28.0, 18.0, focus ? Ivory : Pale, 27.0, true, 0.5);
    }
    line(a, t + 569.0, l + 1084.0, t + 569.0, Pale, 1.2, 0.24);
    if (ready) {
        poseWord(TEXT("方向键或 WASD  预览     ·     0–7  直选     ·     鼠标点击使用"), a, t + 610.0, 18.0,
                 Pale, 735.0, true);
    } else {
        poseWord(UTF8_TO_TCHAR(nl::postureReason(status)), a, t + 610.0, 21.0, Amber, 735.0, true);
    }
    const bool commit = ready && zone(nl::ui::ConfirmPose, l + 818.0, t + 584.0, 266.0, 54.0);
    rect(l + 818.0, t + 584.0, 266.0, 54.0, ready ? (commit ? Ivory : Sun) : Deep);
    const auto action = same            ? TEXT("继续游戏    Enter")
                        : !ready        ? TEXT("暂时不可用")
                        : selected == 0 ? TEXT("起身    Enter")
                                        : TEXT("使用动作    Enter");
    poseWord(action, l + 951.0, t + 611.0, 20.0, ready ? Ink : Pale, 245.0, true, 0.5);
    return;
}
