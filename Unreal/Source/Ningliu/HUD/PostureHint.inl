// Play only, after TrackHUD.inl. Keep the central interaction hint intact.
if (M->bGuide && M->Sim->posture.active()) {
    const auto& gesture = M->Sim->posture;
    const int id = gesture.goal() ? gesture.goal() : gesture.mode();
    const bool stuck = gesture.blocked();
    const double x = W - margin - 279.0, y = H - 91.0;
    rect(x, y, 279.0, 50.0, BlueBlack, 0.89);
    rect(x, y, 4.0, 50.0, stuck ? Sun : Ice);
    if (stuck) {
        word(TEXT("头顶受限，先往外退"), x + 139.0, y + 24.0, 18.0, Amber, true, 0.5, 1.0, false, 254.0);
    } else {
        const FString title = gesture.goal() ? UTF8_TO_TCHAR(nl::postureLabel(id).title) : TEXT("起身中");
        word(title, x + 16.0, y + 24.0, 18.0, Ice, true, 0.0, 1.0, false, 74.0);
        word(TEXT("空格收起  ·  中键动作"), x + 263.0, y + 24.0, 16.0, Ivory, true, 1.0, 1.0, false, 172.0);
    }
    if (!gesture.settled())
        rect(x, y + 47.0, 279.0 * gesture.alpha(), 3.0, Sun, 0.88);
}
