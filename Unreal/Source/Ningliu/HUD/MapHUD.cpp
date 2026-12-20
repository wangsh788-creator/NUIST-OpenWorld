#include "CampusHUDFrame.h"
#include "Engine/Texture2D.h"

namespace NingliuUI {
void FFrame::localMap(double x, double y, double w, double h, nl::V center, double size, bool full) {
#include "BusHUDText.inl"
    double step = w / size;
    nl::V tl = center - nl::V{w * 0.5, h * 0.5} * (1.0 / step);
    auto at = [&](nl::V p) {
        return (p - tl) * step + nl::V{x, y};
    };
    auto inside = [&](nl::V q, double margin) {
        return q.x > x + margin && q.x < x + w - margin && q.z > y + margin && q.z < y + h - margin;
    };
    auto marker = [&](nl::V p, double margin) {
        nl::V v = p - nl::V{x + w / 2, y + h / 2};
        return nl::V{x + w / 2, y + h / 2} +
               v / std::max({1.0, std::abs(v.x) / (w * 0.5 - margin), std::abs(v.z) / (h * 0.5 - margin)});
    };
    rect(x, y, w, h, 0x102638);
    double u0 = nl::clamp((tl.x + 3620.0) / 4096.0, 0, 1), v0 = nl::clamp((tl.z + 1200.0) / 3072.0, 0, 1);
    double u1 = nl::clamp((tl.x + 3620.0 + size) / 4096.0, 0, 1),
           v1 = nl::clamp((tl.z + 1200.0 + h / step) / 3072.0, 0, 1);
    double xx = x + std::max(0.0, (-3620.0 - tl.x) * step), yy = y + std::max(0.0, (-1200.0 - tl.z) * step);
    if (u1 > u0 && v1 > v0)
        pic(M->Scene.Texture(TEXT("map.png")), xx, yy, step * 4096 * (u1 - u0), step * 3072 * (v1 - v0), u0, v0,
            u1 - u0, v1 - v0);
    nl::V play = at(pose.p);
    const double pad = full ? 4.0 : 3.0;
    const auto segmentOnMap = [&](nl::V p, nl::V q, uint32 color, double pen, double alpha) {
        double lo = 0, hi = 1;
        const auto delta = q - p;
        auto axis = [&](double pos, double d, double mn, double mx) {
            if (std::abs(d) < 0.000001)
                return pos >= mn && pos <= mx;
            const double t0 = (mn - pos) / d, t1 = (mx - pos) / d;
            lo = std::max(lo, std::min(t0, t1));
            hi = std::min(hi, std::max(t0, t1));
            return lo < hi;
        };
        if (!axis(p.x, delta.x, x + pad, x + w - pad) || !axis(p.z, delta.z, y + pad, y + h - pad))
            return;
        const auto a = p + delta * lo, b = p + delta * hi;
        if ((b - a).size2() > 0.0001)
            line(a.x, a.z, b.x, b.z, color, pen, alpha);
    };
#include "BusMapTrail.inl"
    if (!sportFocus && !M->bRide && (full || M->Bikes.onQuest() || M->Bikes.valid(driving) || M->GuardHere() >= 0)) {
        for (const auto& span : M->City.fences)
            segmentOnMap(at(span.a), at(span.b), 0x9ad4c6, full ? 1.9 : 1.45, full ? 0.79 : 0.69);
        if (size < 1850.0)
            for (const auto& post : M->City.guards) {
                auto q = at(post.center);
                if (!inside(q, 10.0))
                    continue;
                const double r = full ? 4.0 : 2.5;
                rect(q.x - r - 1, q.z - r - 1, 2 * r + 2, 2 * r + 2, BlueBlack);
                rect(q.x - r, q.z - r, r * 2, r * 2, 0xf1cf73);
                if (full && size < 630.0) {
                    rect(q.x - 8, q.z - 9, 16, 18, Deep);
                    word(TEXT("岗"), q.x, q.z - 0.5, 13, Amber, true, 0.5);
                }
            }
    }
    if (full) {
        zone(nl::ui::MarkAtCursor, x, y, w, h);
        M->MapCursor = tl + nl::V{M->Cursor.X / s - x, M->Cursor.Y / s - y} * (1.0 / step);
        TArray<FVector2D> used;
        nl::V picked = M->MapCursor;
        const FString Main = TEXT(
            "|信息工程大学站|图书馆|东苑大门|东苑南门|气象楼|卸甲甸站|逸夫楼|滨江楼|明德楼|东中苑通道|西苑操场|西苑南门|东苑田径场|风云赛场|中苑主田径场|见山园|游泳馆|樱花大道|中苑老校门|老校门|体育馆南广场|中国气象谷|文畅隧道|文畅人行通道|尚贤楼|行政楼|行政楼车库|");
        for (int tier = 0; !sportFocus && tier < 2; tier++)
            for (const auto& a : M->City.labels) {
                if (a.kind == "commons" && size > 920.0)
                    continue;
                nl::V q = at(a.p);
                if (!inside(q, 23.0))
                    continue;
                FString name = UTF8_TO_TCHAR(a.name.c_str());
                const bool sport = a.kind == "sport" || name == TEXT("东苑体育馆");
                bool important = (sport && size <= 1250.0) || Main.Contains(TEXT("|") + name + TEXT("|")) ||
                                 (size <= 920.0 && (name == TEXT("南气园") || name == TEXT("往昔园") ||
                                                    name == TEXT("滨江楼南广场")));
                if ((tier == 0) != important || (!important && size > 1670))
                    continue;
                bool nearCursor = (M->MapCursor - a.p).len() < size * 0.019;
                double width = name.Len() * 16.0 + 22.0;
                double l = nl::clamp(q.x - width * 0.5, x + 5, x + w - width - 5);
                double row = q.z < y + 56 ? q.z + 27.0 : q.z - 24.0;
                bool overlap = false;
                for (const auto& r : used)
                    if (std::abs(q.x - r.X) < width * 0.97 && std::abs(row - r.Y) < 29)
                        overlap = true;
                if (overlap && !nearCursor)
                    continue;
                if (M->Cursor.X / s >= l && M->Cursor.X / s < l + width &&
                    std::abs(M->Cursor.Y / s - row) < 13.0) {
                    picked = a.p;
                    nearCursor = true;
                }
                used.Add(FVector2D(q.x, row));
                const bool station = a.kind == "metro";
                uint32 hue = station || sport ? Sun : important ? Ivory : Pale;
                rect(q.x - 4, q.z - 4, 8, 8, BlueBlack);
                rect(q.x - 2.5, q.z - 2.5, 5, 5, hue);
                rect(l, row - 13, width, 26, nearCursor ? Sun : BlueBlack, nearCursor ? 1 : 0.88);
                word(name, l + width * 0.5, row - 1, 15, nearCursor ? Ink : hue, important, 0.5);
            }
        M->MapCursor = picked;
        int metres = size > 1900 ? 250 : size > 800 ? 100 : 50;
        double len = metres * step;
        rect(x + w - len - 44, y + h - 66, len + 28, 52, BlueBlack, 0.87);
        word(FString::Printf(TEXT("%d m"), metres), x + w - 30 - len * 0.5, y + h - 48, 15, Ivory, true, 0.5);
        line(x + w - 30 - len, y + h - 27, x + w - 30, y + h - 27, Ivory, 2.0);
        for (double p : {x + w - 30 - len, x + w - 30})
            line(p, y + h - 34, p, y + h - 26, Ivory, 2.0);
    }
    // Show the same coloured glyph for all available shared vehicles,
    // including a flat one. The phone is the only way to read its charge.
    if (!sportFocus && !M->bRide) {
        if (full && size < 925) {
            const auto bay = [&](nl::V position) {
                const auto pt = at(position);
                if (!inside(pt, 17.0))
                    return;
                rect(pt.x - 9, pt.z - 10, 18, 20, 0x135477, 0.92);
                word(TEXT("P"), pt.x, pt.z - 1, 14, White, true, 0.5);
            };
            for (auto p : M->Bikes.racks)
                bay(p);
            for (const auto& g : M->City.guards)
                if (!g.internal())
                    bay(g.bay);
        }
        for (int i = 0; i < int(M->Sim->cars.size()); ++i) {
            if (!M->Bikes.valid(i) || i == driving || M->Bikes.rented(i))
                continue;
            bool mine = i == nl::BikeFleet::own;
            if (!mine && ((full && size > 1170.0) || (!full && size > 520.0)))
                continue;
            const auto pos = at(M->Sim->cars[i].pose.p);
            if (!inside(pos, 10.0) || (play - pos).size2() < 150.0)
                continue;
            const double dot = mine ? 5.0 : 3.3;
            rect(pos.x - dot - 1, pos.z - dot - 1, 2 * dot + 2, 2 * dot + 2, BlueBlack);
            rect(pos.x - dot, pos.z - dot, 2 * dot, 2 * dot, mine ? Sun : 0x46dbc1);
        }
    }
    const auto& goal = M->Goal;
    if (M->HasTransfer()) {
        const auto& trail = M->Transfer.walk;
        for (int j = 0; j < 2; j++)
            for (size_t i = 1; i < trail.size(); ++i)
                segmentOnMap(at(trail[i - 1]), at(trail[i]), j ? Ice : BlueBlack,
                             j ? (full ? 3.4 : 2.3) : (full ? 6.4 : 4.3), j ? 1.0 : 0.8);
        const auto last = at(M->RouteGoal);
        if (inside(last, 9.0))
            diamond(last.x, last.z, full ? 10.0 : 7.0, Ice);
    } else if (M->AfterParking.IsSet && M->Goal.ParkingPost >= 0) {
        const auto last = at(M->AfterParking.Location);
        if (inside(last, 9.0))
            diamond(last.x, last.z, full ? 10.0 : 7.0, Ice);
    }
    if (goal.IsSet && !(M->bFoundBike && M->TrackedBike >= 0 && !full)) {
        const nl::V g = at(goal.Location), r = marker(g, 11.0);
        for (int j = 0; j < 2; j++)
            for (size_t i = 1; i < M->Route.size(); ++i)
                segmentOnMap(at(M->Route[i - 1]), at(M->Route[i]), j ? Sun : BlueBlack,
                             j ? (full ? 3.9 : 2.6) : (full ? 7.0 : 5.0), j ? 1.0 : 0.89);
        diamond(r.x, r.z, full ? 11 : 8, Sun);
    }
    if (!sportFocus && page != ENLPage::Repairs) {
#include "FieldMap.inl"
#include "ContactMap.inl"
    }
    if (inside(play, 0)) {
        auto p = marker(play, 15.0);
        double a = M->bRide ? pose.ang : driving >= 0 ? pose.ang : M->ViewYaw;
        auto f = nl::front(a), r = f.cw();
        for (int i = 0; i < 2; i++) {
            nl::V top = p + f * 13.0, u = p - f * 8.0 + r * 8.0, v = p - f * 8.0 - r * 8.0;
            auto segment = [&](nl::V a1, nl::V b1) {
                line(a1.x, a1.z, b1.x, b1.z, i ? White : BlueBlack, i ? 3.7 : 7.5);
            };
            segment(top, u);
            segment(top, v);
            segment(u, p);
            segment(v, p);
            if (i)
                segment(p, top);
        }
    }
    // Use the same on-court spawn as the side panel. East and West each
    // have two nearby sites, so put their captions on opposite sides.
    if (sportFocus) {
        using namespace nl::ui;
        const auto label = [&](int code, const TCHAR* title, bool basketball) {
            const auto q = at(M->Destination(code - FirstDestination).p);
            if (!inside(q, 11.0))
                return;
            const uint32 hue = basketball ? Sun : Ice;
            const double width = 16.0 * FCString::Strlen(title) + 21.0;
            const double left = nl::clamp(q.x - width / 2, x + 6, x + w - width - 6);
            const bool below = q.z < y + 54.0 || (basketball && q.z < y + h - 70.0);
            const double mid = q.z + (below ? 29.0 : -29.0);
            const bool hover = zone(code, left, mid - 14, width, 28);
            line(q.x, q.z, q.x, mid, hue, 1.4, 0.89);
            rect(q.x - 5, q.z - 5, 10, 10, BlueBlack);
            rect(q.x - 3, q.z - 3, 6, 6, hue);
            rect(left, mid - 14, width, 28, hover ? hue : BlueBlack, hover ? 1.0 : 0.95);
            word(title, left + width * .5, mid - 1, 15, hover ? Ink : hue, true, .5);
        };
        label(EastBasket, TEXT("东苑篮球场"), true);
        label(WestBasket, TEXT("西苑篮球场"), true);
        label(WenBasket, TEXT("文园篮球场"), true);
        label(FengBasket, TEXT("风云篮球场"), true);
        label(GymBasket, TEXT("东苑体育馆"), true);
        label(EastPitch, TEXT("东苑足球场"), false);
        label(WestPitch, TEXT("西苑足球场"), false);
        label(MainPitch, TEXT("中苑主球场"), false);
        label(FengFootball, TEXT("风云足球场"), false);
    }
#include "BusMapHUD.inl"
    rect(x + 9, y + 9, 26, 25, BlueBlack, 0.83);
    word(TEXT("N"), x + 22, y + 21, 14, Ivory, true, 0.5);
    rect(x, y + h - 19, full ? 466 : 191, 19, BlueBlack, 0.85);
    word(full
             ? TEXT("© OpenStreetMap contributors     ·     ODbL 1.0     ·     www.openstreetmap.org/copyright")
             : TEXT("© OpenStreetMap contributors"),
         x + 7, y + h - 10, full ? 12.0 : 11.5, Pale, false, 0, 1.0, false, full ? 451.0 : 180.0);
}

void FFrame::drawMap() {
    rect(0, 0, W, H, BlueBlack);
    word(TEXT("校园地图"), 48, 49, 34, Ivory, true);
    word(M->AreaName(), 246, 53, 19, Ice, true);
    word(TEXT("滚轮   缩放      WASD   平移      空格   回到当前位置"), W - 233, 50, 16, Pale, false, 1.0);
    button(nl::ui::ResumePlay, W - 193, 26, 147, 48, TEXT("返回"), TEXT("M"));
    double mapW = W - 386;
    localMap(46, 99, mapW, H - 161, M->MapCenter, M->MapSize, true);
    double x = W - 311;
    word(roam ? FString(TEXT("自由漫游")) : M->StoryLabel(), x, 118, 25, Sun, true, 0, 1, false, 263.0);
    word(M->Clock() + TEXT("     /     ") + weather(), x, 161, 19, Ivory);
    line(x, 190, W - 46, 190, Pale, 1, 0.25);
    const auto& target = M->Goal;
    const bool via = M->HasTransfer() && driving >= 0,
               manual = M->AfterParking.IsSet && target.ParkingPost >= 0;
    word(via      ? TEXT("橙线到站   /   蓝线步行")
         : manual ? TEXT("停车后步行前往")
                  : TEXT("目的地"),
         x, 224, 15, via || manual ? Ice : Pale);
    word(via            ? M->Pin.IsSet ? M->Pin.Label : TEXT("取车点")
         : manual       ? M->AfterParking.Label
         : target.IsSet ? target.Label
                        : TEXT("点击地图标记"),
         x, 263, 23, Ivory, true, 0, 1, false, 257);
    if (via) {
        const bool bus = M->Sim->cars[driving].type == nl::Type::Shuttle;
        word((bus ? TEXT("行车 ") : TEXT("骑行 ")) + Range(M->RouteLength), x, 304, 16, Sun, true, 0, 1, false,
             123.0);
        word(TEXT("步行 ") + Range(M->Transfer.walkLength), x + 131, 304, 16, Ice, true, 0, 1, false, 128.0);
    } else
        word(target.IsSet ? (M->Route.size() > 1
                                 ? (manual ? TEXT("距车位    ") : TEXT("沿路    ")) + Range(M->RouteLength)
                                 : TEXT("直线距离    ") + Range((target.Location - pose.p).len()))
                          : TEXT("右键可取消标记"),
             x, 304, 17, Pale);
    if (roam)
        button(nl::ui::TeleportToMarker, x, 340, 265, 52, TEXT("传送至标记"), TEXT("Enter"), true);
    else
        button(nl::ui::ToggleSandbox, x, 340, 265, 52, TEXT("切换至自由漫游"), TEXT("F5"));
    button(nl::ui::ClearMarker, x, 404, 265, 49, TEXT("清除标记"), TEXT("右键"));
    if (roam) {
        const bool sports = M->bSportsMap;
        button(nl::ui::MapCampus, x, 463, 128, 30, TEXT("快速到达"), TEXT(""), !sports);
        button(nl::ui::MapSports, x + 136, 463, 128, 30, TEXT("运动场地"), TEXT(""), sports);
        if (sports) {
            using namespace nl::ui;
            const auto pair = [&](double y, int left, const TCHAR* l, int right, const TCHAR* r) {
                button(left, x, y, 128, 33, l);
                button(right, x + 136, y, 128, 33, r);
            };
            word(TEXT("篮球    /    H  开始投篮"), x, 517, 16, Ice, true);
            pair(535, EastBasket, TEXT("东苑篮球场"), WestBasket, TEXT("西苑篮球场"));
            pair(572, WenBasket, TEXT("文园篮球场"), FengBasket, TEXT("风云篮球场"));
            button(GymBasket, x, 609, 264, 33, TEXT("东苑体育馆"), TEXT("室内篮球"));
            word(TEXT("足球    /    H  开始练习"), x, 665, 16, Ice, true);
            pair(682, EastPitch, TEXT("东苑足球场"), WestPitch, TEXT("西苑足球场"));
            pair(719, MainPitch, TEXT("中苑主球场"), FengFootball, TEXT("风云足球场"));
            pair(764, MainOval, TEXT("中苑跑道"), FengSprint, TEXT("风云百米"));
        } else {
            const TCHAR* names[] = {TEXT("地铁口"),     TEXT("九柱门"),   TEXT("气象楼"),       TEXT("图书馆"),
                                    TEXT("逸夫楼"),     TEXT("滨江楼"),   TEXT("文达东口"),     TEXT("东苑田径场"),
                                    TEXT("西苑"),       TEXT("明德楼"),   TEXT("老校门"),       TEXT("尚贤楼"),
                                    TEXT("行政楼车库"), TEXT("门前花坛"), TEXT("东苑体育馆"),   TEXT("中国气象谷"),
                                    TEXT("文畅楼梯"),   TEXT("文畅车道"), TEXT("中苑主田径场")};
            for (int i = 0; i < UE_ARRAY_COUNT(names); i++)
                button(nl::ui::FirstDestination + i, x + 136 * (i % 2), 497 + (i / 2) * 27.75, 128, 25, names[i]);
            button(nl::ui::Theatre, x + 136, 746.75, 128, 25, TEXT("风云剧场"));
            button(nl::ui::Garden, x, 774.5, 128, 25, TEXT("见山园"));
            button(nl::ui::Pool, x + 136, 774.5, 128, 25, TEXT("游泳馆"));
        }
    } else {
        if (M->StoryLive()) {
            word(TEXT("给明天的风"), x, 508, 19, Ice, true);
            word(M->StoryTask(), x, 557, 18, Ivory, true, 0, 1.0, false, 262.0);
            button(nl::ui::Letters, x, 605, 265, 51,
                   M->Edition.done()      ? TEXT("翻阅创刊号")
                   : M->Edition.editing() ? TEXT("继续校对")
                                          : TEXT("室友来信"),
                   TEXT("B"), true);
        } else {
            word(TEXT("今天的约定"), x, 510, 20, Ice, true);
            word(TEXT("17:30   气象楼南广场"), x, 555, 19, Ivory, true);
            word(M->LateForPhoto() ? TEXT("室友还在广场等你。") : TEXT("和三位室友拍张合照。"), x, 595, 17,
                 Pale);
        }
    }
    word(roam && M->bSportsMap ? TEXT("橙色   篮球       蓝色   足球       点击场地名称直达")
         : via ? TEXT("橙线   行车路线       蓝线   步行路线       P   门内停车位       ◆   目的地")
             : TEXT("橙线   建议路线       橙点   自有车       绿点   共享车       P   电动车位"),
         46, H - 32, 15, Pale);
    word(TEXT("南京信息工程大学     /     东苑  ·  中苑  ·  西苑"), W - 46, H - 32, 15, Pale, false, 1.0);
    toast();
}

} // namespace NingliuUI
