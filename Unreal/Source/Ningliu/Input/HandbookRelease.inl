// A button still held when closing the manual must be released before
// driving, moving the camera, holding a shot or activating a world gesture.
static const FKey returningKeys[] = {EKeys::LeftMouseButton,
                                     EKeys::RightMouseButton,
                                     EKeys::W,
                                     EKeys::S,
                                     EKeys::A,
                                     EKeys::D,
                                     EKeys::Left,
                                     EKeys::Right,
                                     EKeys::Up,
                                     EKeys::Down,
                                     EKeys::SpaceBar,
                                     EKeys::LeftControl,
                                     EKeys::RightControl,
                                     EKeys::LeftShift,
                                     EKeys::RightShift,
                                     EKeys::Enter,
                                     EKeys::Escape,
                                     EKeys::BackSpace,
                                     EKeys::F1,
                                     EKeys::Tab,
                                     EKeys::Home,
                                     EKeys::F,
                                     EKeys::G,
                                     EKeys::B,
                                     EKeys::L,
                                     EKeys::R,
                                     EKeys::Y,
                                     EKeys::I,
                                     EKeys::T,
                                     EKeys::C,
                                     EKeys::O};
constexpr int keyCount = int(sizeof(returningKeys) / sizeof(returningKeys[0]));
static_assert(keyCount < 32);
if (Handbook.release) {
    Handbook.release &= (1u << keyCount) - 1u;
    for (int i = 0; i < keyCount; ++i)
        if ((Handbook.release & (1u << i)) && !Controller->IsInputKeyDown(returningKeys[i]))
            Handbook.release &= ~(1u << i);
}
auto releasedForGame = [&](FKey K) {
    if (Handbook.release)
        for (int i = 0; i < keyCount; ++i)
            if ((Handbook.release & (1u << i)) && K == returningKeys[i])
                return false;
    return true;
};
auto hold = [&](FKey K) {
    return releasedForGame(K) && Controller->IsInputKeyDown(K);
};
auto press = [&](FKey K) {
    return releasedForGame(K) && Controller->WasInputKeyJustPressed(K);
};
