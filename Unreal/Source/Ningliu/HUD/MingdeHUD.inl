// Two wings in the same local frame. The court is left empty so players can
// see the difference between the outdoor path and the west indoor link.
if (plan.mingde()) {
    const double width = large ? w * 0.548 : w, sx = width / 63.7, sy = h / 49.6;
    auto U = [&](double a) {
        return x + (a + 26.24) * sx;
    };
    auto Vp = [&](double q) {
        return y + (q + 42.34) * sy;
    };
    auto fill = [&](double a, double n, double btmX, double btmY, uint32 color) {
        rect(U(a), Vp(n), (btmX - a) * sx, (btmY - n) * sy, color);
    };
    using namespace nl::mingde;
    rect(x, y, width, h, 0x112d37, 0.97);
    fill(-25.7, southLimit, 25.7, 6.82, 0x315764);
    fill(left, farWall, curveX, court, 0x315764);
    for (int i = 0; i < 28; ++i) {
        const double dx = curveR * i / 28.0;
        const double start = std::max(farWall, curveY - std::sqrt(curveR * curveR - dx * dx));
        fill(curveX + dx, start, curveX + dx + curveR / 28.0 + 0.013, court, 0x315764);
    }
    fill(west, court, east, southLimit, 0x286257);
    fill(west, southLimit, throat, -1.64, 0x286257);
    fill(left, -6.81, plan.stairEnd(), -0.85, 0x3b6b7a);
    fill(left, 0.94, plan.stairEnd(), 6.81, 0x3b6b7a);
    for (int j = 0; j < 6; ++j) {
        const double z = Vp(1.443 + j * 0.919);
        line(U(left + 0.52), z, U(plan.stairEnd() - 0.498), z, Ice, large ? 1.71 : 0.8, 0.51);
    }
    for (int i = 0; i < int(plan.rooms.size()); ++i) {
        const auto& r = plan.rooms[i];
        const bool onMap =
            large && zone(nl::ui::FirstRoom + i, U(r.a), Vp(r.n), r.width() * sx, r.depth() * sy);
        const bool north = i >= southRooms;
        const double lx = x + width + (north ? 285.0 : 24.0),
                     ly = y + 47.0 + (north ? i - southRooms : i) * 43.0;
        const bool onList = large && zone(nl::ui::FirstRoom + i, lx, ly, 248.0, 39.0);
        const bool picked = onMap || onList || M->GuidedRoom == i;
        const uint32 bg = picked ? Sun : i == current ? Ice : north ? 0x16473f : 0x183e59;
        const uint32 fg = picked || i == current ? BlueBlack : Ivory;
        const double pad = large ? 1.7 : 0.6;
        rect(U(r.a) + pad, Vp(r.n) + pad, r.width() * sx - pad * 2.0, r.depth() * sy - pad * 2.0, bg);
        line(U(r.door - 0.774), Vp(r.gallery()), U(r.door + 0.774), Vp(r.gallery()), Ice, large ? 3.7 : 1.27);
        if (r.width() > 13.55)
            line(U(r.b - 2.15), Vp(r.gallery()), U(r.b - 0.686), Vp(r.gallery()), Ice, large ? 3.7 : 1.27);
        if (large) {
            const FString number = FString::Printf(TEXT("%d%02d"), plan.shownLevel(), r.id);
            word(number, U((r.a + r.b) * 0.5), Vp(r.center()), 16, fg, true, 0.5);
            rect(lx, ly, 248.0, 39.0, bg);
            word(number, lx + 11, ly + 19, 17, fg, true);
            word(M->RoomLabel(i, true), lx + 68, ly + 19, 16, fg, true);
            int openSeats = 0;
            for (int k = 0; k < int(plan.chairs.size()); ++k)
                if (plan.chairs[k].room == i && plan.chairs[k].person < 0 && plan.seat != k)
                    ++openSeats;
            word(FString::Printf(TEXT("%d 空座"), openSeats), lx + 236, ly + 19, 14, fg, false, 1.0, 0.87);
        }
    }
    if (!plan.level)
        for (auto q : {nl::V{0.0, 6.76}, gate}) {
            line(U(q.x - 2.39), Vp(q.z), U(q.x + 2.39), Vp(q.z), Sun, large ? 5.0 : 2.6);
        }
    const double axis = U(nl::mingde::passage);
    const bool toNorth = M->GuidedRoom >= southRooms, toSouth = M->GuidedRoom >= 0 && !toNorth;
    const bool route = (toNorth && !inNorth(plan.pos)) || (toSouth && plan.pos.z < southLimit);
    const uint32 accent = route ? Sun : 0xb3dac6;
    line(axis, Vp(0.16), axis, Vp(-30.92), accent, large ? 4.0 : 1.9, 0.93);
    if (route && large)
        for (double z : {-10.37, -15.346, -20.322, -25.298})
            for (double dir : {-1.0, 1.0})
                line(axis, Vp(z), axis + dir * 6.0, Vp(z + (toNorth ? 1.14 : -1.14)), Sun, 2.0);
    if (large) {
        word(TEXT("南楼"), x + width + 24, y + 20, 21, Ivory, true);
        word(TEXT("北楼"), x + width + 285, y + 20, 21, Ice, true);
        word(TEXT("西连廊"), U(-12.31), Vp(-14.42), 17, Ivory, true, 0.5);
        word(TEXT("室外中庭"), U(9.47), Vp(-14.42), 16, Pale, false, 0.5, 0.79);
        word(TEXT("北楼"), U(28.836), Vp(-28.341), 19, Ice, true, 0.5);
        word(TEXT("南楼"), U(29.821), Vp(0.142), 19, Ice, true, 0.5);
        word(TEXT("梯"), U(plan.divider()), Vp(-3.81), 15, Ivory, true, 0.5);
        if (!plan.level) {
            word(TEXT("北楼入口"), U(doorX), Vp(court + 2.4), 14, Sun, true, 0.5);
            word(TEXT("南门"), U(0.0), Vp(4.142), 14, Sun, true, 0.5);
        }
        const double lx = x + width + 285.0;
        word(TEXT("西连廊通往南北楼"), lx, y + 245, 17, Ice, true);
        word(TEXT("从南楼 01 室西侧进入连廊。"), lx, y + 278, 16, Ivory);
        word(TEXT("楼梯和电梯在南楼西端。"), lx, y + 310, 16, Ivory);
    }
    const double xx = U(plan.pos.x), yy = Vp(plan.pos.z);
    const auto dir = nl::front(M->ViewYaw - b.yaw) * (large ? 19.0 : 9.0);
    line(xx, yy, xx + dir.x, yy + dir.z, BlueBlack, large ? 6.0 : 4.0);
    line(xx, yy, xx + dir.x, yy + dir.z, Ivory, large ? 3.0 : 2.0);
    diamond(xx, yy, large ? 9.0 : 5.0, Sun);
    return;
}
