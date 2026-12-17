#include "TeachingPlan.h"
#include "TraversalMotion.h"

namespace nl {
namespace {
TeachingSite wing(const char* name, V origin, double degrees, V offset, double rotation, double w, double d,
                  double base, double rise, int floors, double door, double apron, bool east = false) {
    const double yaw = -degrees * tau / 360.0;
    return {name,
            origin + right(yaw) * offset.x - front(yaw) * offset.z,
            yaw - rotation,
            w,
            d,
            base,
            rise,
            floors,
            door,
            apron,
            east};
}
}

const TeachingSite& teachingSite(int index) {
    // Origins and landings match Models/Landmarks and the walkable routes.dat.
    // Interior room assignments, timetables and decor are fictional.
    static const TeachingSite sites[] = {
        wing("尚贤楼", {-1914.84, 261.076}, 9.87, {}, 0.0, 71.48, 17.71, 0.93, 3.64, 8, 9.948, 2.20),
        wing("明德楼", {-1917.0, 189.0}, 8.9, {-1.66, 19.86}, 0.0, 51.84, 14.08, 0.51, 3.743, 7, 0.0, 1.04),
        wing("文德楼", {-1672.0, 312.0}, 9.56, {-20.9375, 1.016}, 0.0, 56.915, 18.68, 4.26, 3.71, 6, 0.0, 1.36,
             true),
        wing("南阶教室", {-1971.59, 267.4325}, 10.45, {}, 0.0, 24.065, 14.207, 0.055, 7.58, 1, -9.22, 1.24),
        wing("逸夫楼", {-2595.32, 508.67}, 7.5, {-13.49, 14.88}, 0.177, 27.54, 18.74, 0.38, 3.88, 5, 0.0, 0.82),
        wing("滨江楼", {-2848.0, 774.0}, 30.0, {33.56, 16.82}, -10.8 * tau / 360.0, 44.50, 20.68, 0.055, 3.86,
             6, -4.25, 1.23)};
    // Only the library's central shell is occupied. The side towers,
    // front colonnade and northern stair remain part of the outdoor map.
    static const TeachingSite libraryWing = wing("图书馆", {-2386.63, 381.03}, 6.953, {}, 0.0, 31.66, 35.24,
                                                 0.683, 3.97, library::floors, 0.0, 1.34);
    if (commons::valid(index))
        return commons::floor(index);
    if (index == changwangSite)
        return changwang::building();
    if (index == oufangSite)
        return oufang::building();
    if (index == librarySite)
        return libraryWing;
    static_assert(sizeof(sites) / sizeof(sites[0]) == teachingCount);
    return sites[std::clamp(index, 0, teachingCount - 1)];
}

int schoolEntrance(Pose p, double reach) {
    for (int i = 0; i < teachingCount; ++i) {
        const auto& s = teachingSite(i);
        const auto d = s.local(p.p) - s.threshold(s.apron);
        const double across = s.east ? d.z : d.x, toward = s.east ? d.x : d.z;
        if (toward < -1.65 || toward > reach || std::abs(across) > (i == 0 ? 4.47 : i == 2 ? 3.82 : 2.64))
            continue;
        if (std::abs(p.h - s.base) < 0.59)
            return i;
    }
    if (mingde::entrance(p, reach))
        return mingde::index;
    if (changwang::entrance(p, reach))
        return changwangSite;
    if (oufang::entrance(p, reach))
        return oufangSite;
    return library::entrance(p, reach) ? librarySite : commons::near(p, reach);
}

void PlanBox::push(V& p, double radius) const {
    if (!inside(p, radius))
        return;
    V d = p - center;
    const double dx = half.x + radius - std::abs(d.x), dz = half.z + radius - std::abs(d.z);
    if (dx < dz)
        p.x += (d.x < 0 ? -1.0 : 1.0) * (dx + 0.0001);
    else
        p.z += (d.z < 0 ? -1.0 : 1.0) * (dz + 0.0001);
}

void TeachingPlan::enter(int index, int floor) {
    if (index < 0 || index >= planSites)
        return;
    card.panel = nl::library::Panel::Plan;
    card.north = false;
    northMingde = false;
    commonRoom = {};
    site = index;
    changeLevel(floor < 0 ? entranceLevel() : floor, false);
}

void TeachingPlan::leave() {
    site = -1;
    level = 0;
    between = seat = -1;
    pos = {};
    speed = 0.0;
    rooms.clear();
    walls.clear();
    props.clear();
    desks.clear();
    chairs.clear();
}

void TeachingPlan::changeLevel(int floor, bool atLift) {
    if (!active())
        return;
    const auto& b = building();
    level = std::clamp(floor, 0, b.levels - 1);
    between = seat = -1;
    speed = 0.0;
    arrange();
    if (atLift && !b.auditorium()) {
        pos = {divider(), -0.18};
        facing = b.yaw + tau * 0.25;
    } else {
        pos = b.threshold(-1.94);
        facing = b.inward();
        if (social()) {
            pos = {0.0, innerD() - 1.65};
            facing = b.yaw;
        } else if (b.auditorium()) {
            pos.x = b.axis;
            pos.z = innerD() - 1.4;
            facing = b.yaw + 1.02;
        }
        if (level != entranceLevel() && !b.east) {
            pos = {b.axis, 1.12};
            facing = b.yaw - tau * 0.25;
        }
    }
    smoothHeight = ground(pos);
}

void TeachingPlan::arrange(bool connected) {
    rooms.clear();
    walls.clear();
    props.clear();
    desks.clear();
    chairs.clear();
    const auto& b = building();
    if (social()) {
        commons::arrange(*this);
        return;
    }
    if (b.auditorium()) {
        rooms.push_back({-innerW(), innerW(), -innerD(), innerD(), 1, RoomUse::Forum, b.axis});
        furnish(0);
        return;
    }
    auto wall = [&](double x, double z, double w, double d) {
        if (w > 0.01 && d > 0.01)
            walls.push_back({{x, z}, {w * 0.5, d * 0.5}, b.rise - 0.15});
    };
    // Lift and two half-flights share one bay. The stair aperture itself is
    // excluded from all horizontal floor slabs.
    wall(divider(), -hall, stairWidth, 0.155);
    wall(stairEnd(), (-innerD() - hall) * 0.5, 0.17, innerD() - hall);
    wall(stairEnd(), (innerD() + start) * 0.5, 0.17, innerD() - start);
    if (library()) {
        nl::library::arrange(*this);
        return;
    }
    auto roomsAlong = [&](double x0, double x1, int side) {
        if (x1 - x0 < 3.3)
            return;
        const int n = std::max(1, int(std::round((x1 - x0) / (oufang() ? 10.0 : 12.85))));
        const double pitch = (x1 - x0) / n;
        for (int j = 0; j < n; ++j) {
            const double origin = x0 + pitch * j, back = origin + pitch;
            const double a = mingde() && connected && rooms.empty() ? nl::mingde::throat : origin;
            const double w = back - a, door = a + std::min(1.64, w * 0.29);
            const int serial = int(rooms.size());
            const int pick = (serial + level * 2 + site) % 6;
            RoomUse kind = RoomUse::Classroom;
            if (pick == 1)
                kind = RoomUse::Weather;
            if (pick == 2)
                kind = RoomUse::Computer;
            if (pick == 3)
                kind = RoomUse::Seminar;
            if (pick == 5)
                kind = RoomUse::Reading;
            if (changwang())
                kind = nl::changwang::kind(level, serial + 1);
            else if (oufang())
                kind = nl::oufang::kind(level, serial + 1);
            else if (serial == 0 && level == 0) {
                const RoomUse thematic[] = {RoomUse::Classroom, RoomUse::Computer, RoomUse::Weather,
                                            RoomUse::Forum,     RoomUse::Reading,  RoomUse::Seminar};
                kind = thematic[site];
            }
            if (w < 7.55)
                kind = RoomUse::Lounge;
            const double v0 = side < 0 ? -innerD() : hall, v1 = side < 0 ? -hall : innerD();
            rooms.push_back({a, back, v0, v1, serial + 1, kind, door});
            const double edge = side * hall;
            if (kind != RoomUse::Lounge) {
                // Double-width, unobstructed openings, plus a rear opening in long rooms.
                double near = door - 0.804, far = door + 0.804;
                wall((a + near) * 0.5, edge, near - a, 0.145);
                if (w > 13.55) {
                    const double last = back - 2.15;
                    wall((last + far) * 0.5, edge, last - far, 0.145);
                    wall(back - 0.343, edge, 0.686, 0.145);
                } else
                    wall((back + far) * 0.5, edge, back - far, 0.145);
            }
            if (a > stairEnd() + 0.005)
                wall(a, (v0 + v1) * 0.5, 0.143, v1 - v0);
            if (j == n - 1 && back < innerW() - 0.005)
                wall(back, (v0 + v1) * 0.5, 0.143, v1 - v0);
            furnish(serial);
        }
    };
    roomsAlong(stairEnd(), innerW(), -1);
    if (b.east)
        roomsAlong(stairEnd(), innerW(), 1);
    else {
        roomsAlong(stairEnd(), b.axis - 3.21, 1);
        roomsAlong(b.axis + 3.21, innerW(), 1);
        if (level == entranceLevel()) {
            // Paired columns frame the public entrance but leave the central line clear.
            for (double sign : {-1.0, 1.0})
                props.push_back({{b.axis + sign * 2.54, innerD() * 0.615}, {0.194, 0.194}, b.rise});
        }
    }
    if (oufang() && level == entranceLevel())
        nl::oufang::furnishGallery(*this);
    if (changwang())
        nl::changwang::furnishHall(*this);
    if (mingde() && connected) {
        // Keep 01-07, their state slots and all chair indices in place.
        // New rooms face the north building's own transverse corridor.
        constexpr RoomUse types[] = {RoomUse::Classroom, RoomUse::Weather, RoomUse::Computer, RoomUse::Seminar};
        constexpr double north = nl::mingde::farWall, edge = nl::mingde::hallLine, width = 12.11;
        for (int j = 0; j < nl::mingde::northRooms; ++j) {
            const int i = int(rooms.size());
            const double a = nl::mingde::left + width * j, e = a + width, door = a + 1.76;
            rooms.push_back({a, e, north, edge, i + 1, types[(j + level) % 4], door});
            wall((a + door - 0.804) * 0.5, edge, door - 0.804 - a, 0.145);
            wall((e + door + 0.804) * 0.5, edge, e - door - 0.804, 0.145);
            wall(e, (north + edge) * 0.5, 0.143, edge - north);
            furnish(i);
        }
        nl::mingde::furnishHall(*this);
    }
}

double TeachingPlan::tier(const StudyRoom& room, double x) {
    if (room.kind == RoomUse::Forum)
        return 0.178 * clamp(std::floor((x - room.a - 3.77) / 1.82) + 1.0, 0.0, 10.0);
    return 0.0;
}

void TeachingPlan::furnish(int number) {
    const auto& room = rooms[number];
    const bool compact = mingde() && number == 0 && room.a > stairEnd() + 0.1;
    if (room.kind == RoomUse::Lounge) {
        props.push_back(
            {{(room.a + room.b) * 0.5, room.center() + room.side() * 1.26}, {room.width() * 0.34, 0.38}, 1.01});
        return;
    }
    if (room.hasScreen())
        props.push_back({room.lectern(), {0.346, 0.608}, 1.19});
    else {
        props.push_back({{room.a + 0.44, room.center()}, {0.31, room.depth() * 0.39}, 2.48});
        props.push_back({{room.b - 0.39, room.center()}, {0.26, room.depth() * 0.385}, 2.23});
    }
    if (room.laboratory()) {
        props.push_back({{room.b - 0.333, room.center()}, {0.272, room.depth() * 0.331}, 2.69});
        if (room.kind == RoomUse::Weather)
            props.push_back({{room.b - 0.403, room.outer() - room.side() * 0.405}, {0.231, 0.231}, 1.86});
    }
    if (room.kind == RoomUse::Seminar) {
        // A shared seminar table with chairs facing each other, leaving a
        // continuous aisle to the podium on both sides and across the back.
        const int index = int(desks.size());
        const double width = compact ? 5.437 : std::min(room.width() - 5.21, 9.82);
        const int count = std::max(3, int(width / 1.079));
        const V center = {(room.a + room.b) * 0.5 + 0.533, room.center()};
        desks.push_back({center, width, number, 0, 0, count * 2, 0.0});
        props.push_back({center, {width * 0.5, 1.233}, 1.107});
        for (int side : {-1, 1})
            for (int j = 0; j < count; ++j) {
                const int seed = level * 139 + number * 53 + site * 227 + j * 41 + side * 18;
                V point = center + V{width * ((j + 0.5) / count - 0.5), side * 0.994};
                const int variant = j != 0 && seed % 7 < 3 ? (seed / 3) % 8 : -1;
                chairs.push_back({point, number, index, side * (j + 1), variant});
            }
        return;
    }
    const bool lecture = room.kind == RoomUse::Forum, reading = room.kind == RoomUse::Reading;
    const int groups = lecture ? 3 : 2;
    double width = lecture ? 3.45 : clamp((room.depth() - 2.06) / 2.0, 1.18, 2.45);
    int seats = lecture ? 4 : std::clamp(int(width / (room.laboratory() ? 0.867 : 0.713)), 1, 3);
    const double pitch = compact             ? (reading ? 1.783 : 1.492)
                         : lecture           ? 1.82
                         : reading           ? 2.03
                         : room.laboratory() ? 1.94
                                             : 1.81;
    const double first = compact   ? room.a + (reading ? 1.865 : 2.641)
                         : lecture ? room.a + 4.26
                                   : room.a + (reading ? 2.35 : 3.01);
    const int rows =
        compact ? 4 : std::max(1, 1 + int(std::floor((room.b - (reading ? 2.53 : 1.95) - first) / pitch)));
    for (int n = 0; n < rows; ++n)
        for (int g = 0; g < groups; ++g) {
            const double dx = first + n * pitch;
            const double sep = lecture ? 4.54 : width + 1.03;
            const double z = room.center() + (g - (groups - 1) * 0.5) * sep;
            const int index = int(desks.size());
            const double height = tier(room, dx);
            desks.push_back({{dx, z}, width, number, n, g, seats, height});
            props.push_back(
                {{dx + 0.268, z}, {0.577, width * 0.5}, height + (room.laboratory() ? 1.27 : 0.896)});
            for (int k = 0; k < seats; ++k) {
                const V p = {dx + 0.592, z + (k - (seats - 1) * 0.5) * width / seats};
                // Always keep seats open, including a front-row position for the player.
                const int seed = level * 139 + number * 53 + site * 227 + n * 41 + g * 13 + k * 7;
                const int person = (n + g + k > 0 && seed % 23 < (lecture ? 4 : 2)) ? (seed / 3) % 8 : -1;
                chairs.push_back({p, number, index, k, person});
            }
        }
}

int TeachingPlan::roomAt(V p) const {
    for (int i = 0; i < int(rooms.size()); ++i)
        if (rooms[i].contains(p))
            return i;
    return -1;
}

int TeachingPlan::closestSeat(double reach) const {
    const int current = here();
    int result = -1;
    if (current < 0)
        return -1;
    for (int i = 0; i < int(chairs.size()); ++i) {
        const auto& c = chairs[i];
        if (c.room != current || c.person >= 0)
            continue;
        const double distance = (pos - c.p).len();
        if (distance < reach) {
            result = i;
            reach = distance;
        }
    }
    return result;
}

bool TeachingPlan::byDoor() const {
    if (!active() || level != entranceLevel() || between >= 0)
        return false;
    const auto& b = building();
    if (mingde() && nl::mingde::byNorth(pos))
        return true;
    if (library())
        return std::abs(pos.z) > innerD() - 2.05 && std::abs(pos.x) < 2.53;
    auto p = pos - b.threshold();
    if (oufang())
        return std::abs(p.x) < 2.11 && std::abs(p.z) < 2.15;
    return b.east ? -p.x < 2.2 && std::abs(p.z) < 1.57
                  : -p.z < 2.15 && std::abs(p.x) < (b.auditorium() ? 1.25 : 2.48);
}

bool TeachingPlan::byLift() const {
    return active() && !building().auditorium() && between < 0 && pos.z < 0.28 && (pos - lift()).size2() < 3.99;
}

bool TeachingPlan::byDesk() const {
    const int room = here();
    return room >= 0 && rooms[room].hasScreen() && (pos - rooms[room].lectern()).size2() < 2.15;
}

double TeachingPlan::seatedBearing(const StudyChair& chair) const {
    if (social() || library() || rooms[chair.room].kind == RoomUse::Seminar)
        return turn(building().yaw + (chair.slot > 0 ? 0.0 : halfTurn));
    return turn(building().yaw - tau * 0.25);
}

bool TeachingPlan::sit(int index) {
    if (!active() || seat >= 0 || index < 0 || index >= int(chairs.size()) || chairs[index].person >= 0 ||
        between >= 0)
        return false;
    const auto& target = chairs[index];
    if (target.room != here() || (pos - target.p).len() > 1.62)
        return false;
    beforeSeat = pos;
    seat = index;
    pos = target.p;
    speed = 0.0;
    smoothHeight = ground(pos);
    facing = seatedBearing(target);
    return true;
}

bool TeachingPlan::aisleFor(int index, V& q) const {
    if (!active() || index < 0 || index >= int(chairs.size()) || between >= 0)
        return false;
    const auto& c = chairs[index];
    const V forward = front(seatedBearing(c) - building().yaw), side = forward.cw();
    // Step off behind the chair. At a back wall the neighbouring aisle or
    // the clear strip in front of the desk can be nearer instead.
    for (double along : {-0.638, -0.81, 1.236, 1.348, 0.0})
        for (double across : {0.0, 0.279, -0.279, 0.572, -0.572, 1.0, -1.0}) {
            V p = c.p + forward * along + side * across;
            if ((p - c.p).size2() < 2.5 && roomAt(p) == c.room && canStand(p)) {
                q = p;
                return true;
            }
        }
    for (int ring = 1; ring <= 12; ++ring)
        for (int i = 0; i < 36; ++i) {
            V p = c.p + front(nl::tau * i / 36.0) * (ring * 0.126);
            if (roomAt(p) == c.room && canStand(p)) {
                q = p;
                return true;
            }
        }
    return false;
}

bool TeachingPlan::changeSeat(int step) {
    if (seat < 0 || !active() || !step)
        return false;
    const int total = int(chairs.size()), room = chairs[seat].room;
    // Room-local cycling is intentionally deterministic. Never take an
    // occupied desk or put the player back in the old room on standing up.
    for (int k = 1; k < total; ++k) {
        const int id = (seat + (step > 0 ? k : -k) + total) % total;
        if (chairs[id].room != room || chairs[id].person >= 0)
            continue;
        V clear;
        if (!aisleFor(id, clear))
            continue;
        seat = id;
        beforeSeat = clear;
        pos = chairs[id].p;
        smoothHeight = ground(pos);
        speed = 0.0;
        facing = seatedBearing(chairs[id]);
        return true;
    }
    return false;
}

void TeachingPlan::stand() {
    if (seat < 0)
        return;
    seat = -1;
    pos = beforeSeat;
    speed = 0;
    smoothHeight = ground(pos);
}

bool TeachingPlan::canStand(V p) const {
    if (!active() || !std::isfinite(p.x + p.z))
        return false;
    if (oufang()) {
        if (!nl::oufang::within(p, level, radius - 0.001))
            return false;
    } else if (mingde()) {
        if (!nl::mingde::within(p, radius - 0.001))
            return false;
    } else if (std::abs(p.x) > innerW() - radius + 0.001 || std::abs(p.z) > innerD() - radius + 0.001)
        return false;
    if (library() && p.x < stairEnd() && (p.z < -hall || p.z > 7.19))
        return false;
    for (const auto& box : walls)
        if (box.inside(p, radius - 0.001))
            return false;
    for (const auto& box : props)
        if (box.inside(p, radius - 0.001))
            return false;
    if (!building().auditorium() && p.x < stairEnd() && p.z > start) {
        if (std::abs(p.x - divider()) < radius + 0.04 && p.z < landing() + 0.2)
            return false;
        if (between < 0)
            return false;
    }
    return true;
}

// Compatibility for old frames where PlanBox::push moved a standing player
// a few centimetres back into a wall, or just outside the library shell.
// Require the exact furniture contact left by push(), the same floor/room
// and a clear adjacent edge. Never relocate arbitrary or deeply buried data.
bool TeachingPlan::restoreAisle(V& at) const {
    if (canStand(at))
        return true;
    if (!active() || seat >= 0 || between >= 0 || !std::isfinite(at.x + at.z))
        return false;
    const int room = roomAt(at);
    const double edge = innerW() - radius;
    bool shallow = false;
    for (const auto& wall : walls)
        if (wall.inside(at, radius - 0.001)) {
            if (wall.inside(at, radius - 0.052))
                return false;
            shallow = true;
        }
    const bool rim = library() && std::abs(at.x) > edge + 0.001 && std::abs(at.x) < edge + 0.006;
    if (!shallow && !rim)
        return false;
    V found = at;
    double best = 1.0; // squared metres
    for (const auto& item : props) {
        const V d = at - item.center, limit = item.half + V{radius + 0.0001, radius + 0.0001};
        const bool side = shallow && std::abs(std::abs(d.z) - limit.z) < 0.00001 && std::abs(d.x) < limit.x;
        const bool end = rim && std::abs(std::abs(d.x) - limit.x) < 0.00001 && std::abs(d.z) < limit.z;
        if (!side && !end)
            continue;
        for (double sign : {-1.0, 1.0}) {
            V q = at;
            if (side)
                q.x = item.center.x + sign * limit.x;
            else {
                q.x = clamp(q.x, -edge, edge);
                q.z = item.center.z + sign * limit.z;
            }
            for (const auto& wall : walls)
                wall.push(q, radius);
            const double delta = (q - at).size2();
            if (delta < best && roomAt(q) == room && canStand(q)) {
                found = q;
                best = delta;
            }
        }
    }
    if (best >= 1.0)
        return false;
    at = found;
    return true;
}

double TeachingPlan::ground(V p) const {
    if (social())
        return base();
    const auto& b = building();
    if (b.auditorium()) {
        const double stage = p.x < rooms[0].a + 2.213 && std::abs(p.z) < 5.35 ? 0.131 : 0.0;
        return b.base + tier(rooms[0], p.x) + stage;
    }
    if (between < 0)
        return base();
    const double slope = clamp((p.z - start) / (landing() - start), 0.0, 1.0);
    return b.base + b.rise * (between + (p.x < divider() ? slope * 0.5 : 1.0 - slope * 0.5));
}

void TeachingPlan::move(V delta) {
    const auto& b = building();
    V q = pos + delta;
    const double w = innerW() - radius, d = innerD() - radius;
    for (int repeat = 0; repeat < 2; ++repeat) {
        if (oufang())
            q = nl::oufang::slide(pos, q, level, radius);
        else if (mingde())
            q = nl::mingde::slide(pos, q, radius);
        else {
            q.x = clamp(q.x, -w, w);
            q.z = clamp(q.z, -d, d);
        }
        for (const auto& item : walls)
            item.push(q, radius);
        for (const auto& item : props)
            item.push(q, radius);
        if (b.auditorium())
            continue;
        const PlanBox rail = {{divider(), (start + landing()) * 0.5}, {0.064, (landing() - start) * 0.5}, 1.1};
        rail.push(q, radius);
        if (between < 0 && q.x < stairEnd() && q.z > start - 0.08 &&
            ((q.x < divider() && level == b.levels - 1) || (q.x >= divider() && level == 0)))
            q.z = start - 0.08;
    }
    const int priorStair = between;
    if (!b.auditorium() && between < 0 && q.z > start && q.x < stairEnd()) {
        const int lower = level - (q.x > divider());
        if (lower >= 0 && lower + 1 < b.levels)
            between = lower;
        else
            q.z = start - 0.08;
    }
    // A furniture correction can push back into the wall it just cleared.
    // Every accepted substep must satisfy the same invariant as a saved pose.
    if (!canStand(q)) {
        between = priorStair;
        return;
    }
    pos = q;
    if (between >= 0 && pos.z <= start) {
        const int reached = between + (pos.x > divider());
        between = -1;
        if (reached != level) {
            level = reached;
            arrange();
        }
    }
}

void TeachingPlan::sync(Run& sim) const {
    if (!active())
        return;
    if (seat >= 0 || between >= 0)
        sim.posture.reset();
    const auto& b = building();
    sim.player = {b.world(pos), smoothHeight, turn(facing)};
    sim.driving = -1;
    sim.onFloor = true;
    sim.enteredWater = sim.inWater = false;
    sim.impact = 0.0;
    sim.walking = front(facing) * speed;
    sim.motion = speed;
    sim.lift = 0.0;
}

#include "PostureSchool.inl"
#include "TraversalSchool.inl"

void TeachingPlan::walk(Run& sim, double dt, const Commands& keys) {
    if (!active())
        return;
    const auto& b = building();
    dt = clamp(dt, 0.0, 0.25);
    const double yaw = keys.view - b.yaw;
    V input = front(yaw) * keys.throttle + right(yaw) * keys.steer;
    const double amount = clamp(input.len(), 0.0, 1.0);
    if (TraversalRoom::step(*this, sim, dt, keys))
        return;
    if (sim.posture.active() && walkPosture(sim, dt, keys, input, amount)) {
        // Rejoin the standard height, clock and world-space sync below.
    } else if (seat < 0 && amount > 0.001) {
        const double step = amount * (keys.sprint ? 4.64 : 2.72) * dt;
        const int slices = std::max(1, int(std::ceil(step / 0.056)));
        const V dir = input.unit();
        const double diff = turn(input.yaw() + b.yaw - facing);
        facing = turn(facing + diff * (1.0 - std::exp(-18.0 * dt)));
        V was = pos;
        for (int i = 0; i < slices; ++i)
            move(dir * (step / slices));
        const double travelled = (pos - was).len();
        sim.metres += travelled;
        sim.cadence = turn(sim.cadence + tau * travelled / (between >= 0 ? 1.64 : keys.sprint ? 2.84 : 1.96));
        speed = mix(speed, travelled / std::max(0.00001, dt), 1.0 - std::exp(-19.0 * dt));
    } else
        speed *= std::exp(-22.0 * dt);
    smoothHeight = between >= 0 ? ground(pos) : mix(smoothHeight, ground(pos), 1.0 - std::exp(-27.0 * dt));
    sync(sim);
    sim.skytime = std::fmod(sim.skytime + dt * sim.clockRate, 1440.0);
}

// Small continuous boom sweep in local coordinates. Contents of the same
// floor have one source of truth for walking, marked seats and the camera.
double TeachingPlan::sight(V from, V to, double startY, double endY) const {
    const V v = to - from;
    const int samples = std::clamp(int(std::ceil(v.len() / 0.06)), 5, 160);
    for (int i = 1; i <= samples; ++i) {
        const double t = double(i) / samples;
        const V p = from + v * t;
        double h = mix(startY, endY, t);
        const double lining = social() ? 0.422 : library() ? 0.278 : 0.09;
        bool hit = oufang()   ? !nl::oufang::within(p, level, 0.237)
                   : mingde() ? !nl::mingde::within(p, 0.263)
                              : std::abs(p.x) > innerW() - lining || std::abs(p.z) > innerD() - lining;
        if (between < 0 && (h > base() + building().rise - 0.39 || h < ground(p) + 0.22))
            hit = true;
        for (const auto& wall : walls)
            if (wall.inside(p, library() ? 0.291 : mingde() ? 0.201 : 0.105)) {
                hit = true;
                break;
            }
        for (const auto& prop : props)
            if (h < base() + prop.height + 0.095 && prop.inside(p, 0.095)) {
                hit = true;
                break;
            }
        // At the apex of a vault the shoulder camera passes along the
        // blackboard, downscreen roller and projector. Their brackets extend
        // beyond a partition but should never block an aisle at ground level.
        if (!hit && !social() && !library() && h > base() + 0.669) {
            for (const auto& room : rooms)
                if (room.hasScreen()) {
                    const bool auditoriumRoom = room.kind == RoomUse::Forum;
                    const double dz = std::abs(p.z - room.center()), dx = p.x - room.a;
                    if (dx >= -0.08 && dx < 0.591 &&
                        dz < (auditoriumRoom ? 4.64 : std::min(2.814, room.depth() * 0.5 - 0.215))) {
                        hit = true;
                        break;
                    }
                    if (dz < 0.364 && std::abs(dx - (auditoriumRoom ? 6.65 : 3.77)) < 0.392 &&
                        h >= base() + (auditoriumRoom ? 4.51 : std::min(building().rise - 0.47, 2.656))) {
                        hit = true;
                        break;
                    }
                }
        }
        if (between >= 0 &&
            (p.x > stairEnd() - 0.12 || h < ground(p) + 0.19 || h > ground(p) + building().rise - 0.47))
            hit = true;
        if (hit)
            return double(i - 1) / samples;
    }
    return 1.0;
}
}
