// Furniture shares the plan's exact desk, chair, aisle and platform positions.
void shadow(Geometry& g, double x, double y, double z, double w, double d) {
    const double l = x - w * 0.5, r = x + w * 0.5, n = y - d * 0.5, s = y + d * 0.5;
    g.face({l, n, z + 0.009}, {r, n, z + 0.009}, {r, s, z + 0.009}, {l, s, z + 0.009}, 0x100e16, Shade);
}

void planter(Geometry& g, double x, double y, double h, double k = 1.0) {
    shadow(g, x, y, h, 1.05 * k, 1.05 * k);
    g.rod({x, y, h}, {x, y, h + 0.437 * k}, 0.169 * k, 0xe6dfd1, Matte, 12, 0.233 * k, true);
    g.rod({x, y, h + 0.41 * k}, {x, y, h + 0.45 * k}, 0.243 * k, 0xad9779, Matte, 12);
    g.rod({x, y, h + 0.445 * k}, {x, y, h + 0.46 * k}, 0.209 * k, 0x3c301f, Matte, 12, -1.0, true);
    for (int j = 0; j < 17; ++j) {
        const double a = j * 2.39, length = (0.25 + 0.115 * std::sin(j * 13.2)) * k;
        const FVector d(std::sin(a), std::cos(a), 0.0), l(d.Y * 0.069 * k, -d.X * 0.069 * k, 0.0);
        const FVector start(x, y, h + 0.438 * k),
            tip = start + d * length + FVector(0, 0, k * (0.34 + 0.038 * j));
        const auto mid = (start + tip) * 0.5 + FVector(0, 0, 0.128 * k);
        g.face(start, mid - l, tip, mid + l, j % 3 == 0 ? 0x688342 : j % 3 == 1 ? 0x325437 : 0x447053);
        g.rod(start, mid, 0.005 * k, 0x546c2e, Matte, 4);
    }
}

#include "ChangwangScene.inl"
#include "OufangDisplays.inl"
#include "SchoolFurniture.inl"

void desk(Geometry& g, const nl::TeachingPlan& plan, const nl::StudyDesk& b, int i) {
    const auto& room = plan.rooms[b.room];
    const auto& t = g.theme;
    if (room.kind == nl::RoomUse::Seminar) {
        seminarTable(g, plan, b, i);
        return;
    }
    const double x = b.middle.x, y = b.middle.z, z = b.top, w = b.width;
    const bool pc = room.laboratory(), lecture = room.kind == nl::RoomUse::Forum,
               reading = room.kind == nl::RoomUse::Reading;
    const uint32 top = reading ? 0xb48759 : pc ? 0xd2d4c8 : t.desk;
    shadow(g, x + 0.21, y, z, 1.89, w + 0.45);
    g.box(x, y, z + 0.703, 0.606, w, 0.057, top);
    g.box(x, y, z + 0.679, 0.583, w - 0.032, 0.025, t.base);
    g.box(x - 0.238, y, z + 0.42, 0.035, w - 0.101, 0.254, pc ? 0x495e69 : lecture ? t.door : t.trim);
    if (reading)
        studyLamp(g, x, y, z, w, i);
    const bool optics = plan.oufang() && nl::oufang::optical(plan.level, room.id);
    if (optics)
        oufangMesh::experiment(g, b, plan.level, room.id);
    if (!pc) {
        g.box(x, y, z + 0.513, 0.469, w - 0.108, 0.028, tone(top, 0.76));
        if (i % 6 == 2)
            g.box(x + 0.012, y - 0.162, z + 0.541, 0.221, 0.326, 0.035, 0x34628b);
    }
    for (double sign : {-1.0, 1.0}) {
        const double y0 = y + sign * (w * 0.5 - 0.094);
        g.box(x, y0, z + 0.032, 0.095, 0.074, 0.651, Charcoal, Steel);
        g.box(x, y0, z + 0.023, 0.545, 0.078, 0.046, SteelBlue, Steel);
        for (double dx : {-0.214, 0.214})
            g.box(x + dx, y0, z + 0.004, 0.085, 0.091, 0.042, 0x353134);
        g.box(x, y0, z + 0.635, 0.53, 0.057, 0.054, SteelBlue, Steel);
    }
    for (int j = 0; j < b.places; ++j) {
        const int index = i * 43 + j * 17 + plan.level;
        const double p = y + (j - (b.places - 1) * 0.5) * w / b.places;
        const double seat = std::min(0.49, w / b.places - 0.055), sx = x + 0.592;
        g.box(sx, p, z + 0.423, 0.416, seat, 0.053, lecture ? 0x78362d : t.chair);
        g.box(sx + 0.205, p, z + 0.615, 0.058, seat, 0.291, t.chair);
        g.box(sx + 0.208, p, z + 0.855, 0.061, seat, 0.055, lecture ? t.accent2 : t.chair);
        g.box(sx + 0.207, p, z + 0.59, 0.053, seat - 0.092, 0.052, tone(t.chair, 0.74));
        if (lecture) {
            g.box(sx, p, z + 0.052, 0.093, 0.099, 0.374, Charcoal, Steel);
            g.box(sx, p, z + 0.008, 0.25, 0.255, 0.047, Charcoal, Steel);
            g.box(sx + 0.247, p, z + 0.675, 0.012, 0.133, 0.064, t.desk);
        } else
            for (double k : {-0.178, 0.178}) {
                g.box(sx + 0.171, p + k, z + 0.046, 0.029, 0.03, 0.726, 0x707576, Steel);
                g.box(sx - 0.166, p + k, z + 0.026, 0.031, 0.03, 0.401, 0x707576, Steel);
                g.box(sx, p + k, z + 0.015, 0.372, 0.043, 0.037, Charcoal, Steel);
            }
        if (optics)
            continue;
        if (pc && plan.changwang()) {
            changwangMesh::station(g, b, j, index);
            continue;
        }
        if (pc) {
            g.box(x - 0.135, p, z + 0.765, 0.166, 0.24, 0.028, Charcoal);
            g.box(x - 0.173, p, z + 0.788, 0.043, 0.068, 0.221, Charcoal, Steel);
            g.box(x - 0.152, p, z + 0.909, 0.057, 0.544, 0.332, 0x1f252b);
            if (index % 13 != 4) {
                if (plan.oufang())
                    g.art(oufangMesh::uv(9), x - 0.1215, p, z + 1.083, 0.51, 0.28, 1, OufangScreen);
                else
                    g.art(room.kind == nl::RoomUse::Computer ? 9 : 8, x - 0.1215, p, z + 1.083, 0.51, 0.28, 1,
                          Panel);
                g.box(x - 0.121, p - 0.211, z + 0.922, 0.006, 0.015, 0.009, 0x61efcf, Luminous);
            }
            g.box(x + 0.145, p + 0.032, z + 0.762, 0.147, 0.359, 0.021, Charcoal);
            g.paper(261, x + 0.145, p + 0.032, z + 0.786, 0.345, 0.139);
            g.box(x + 0.143, p - 0.207, z + 0.763, 0.092, 0.053, 0.032, 0x363d42);
            if (index % 3)
                g.box(x - 0.025, p - 0.212, z + 0.075, 0.343, 0.117, 0.428, 0x41454a);
        } else {
            if (index % 3 == 0 || reading) {
                g.paper(262 + (index % 2), x + 0.044, p, z + 0.765, 0.243, 0.282, White,
                        0.082 * std::sin(index * 1.4));
                g.rod({x - 0.07, p - 0.168, z + 0.782}, {x + 0.106, p - 0.15, z + 0.782}, 0.009, 0x244361,
                      Matte, 5);
            } else if (index % 7 == 4) {
                const uint32 binder[] = {0x64888b, 0xaf6853, 0x395677};
                for (int k = 0; k < 3; ++k) {
                    g.box(x + 0.015, p + k * 0.014, z + 0.765 + k * 0.037, 0.27, 0.194, 0.032, 0xefe5d1);
                    g.box(x + 0.015, p + k * 0.014, z + 0.797 + k * 0.037, 0.284, 0.208, 0.005,
                          binder[(index + k) % 3]);
                }
            } else if (index % 11 == 3) {
                g.rod({x - 0.08, p, z + 0.763}, {x - 0.08, p, z + 0.955}, 0.037, 0x62a8ac, Matte, 9, 0.035,
                      true);
                g.rod({x - 0.08, p, z + 0.955}, {x - 0.08, p, z + 0.984}, 0.026, Charcoal, Steel, 8, -1, true);
            }
        }
    }
}

int subject(const nl::TeachingPlan& plan, const nl::StudyRoom& room) {
    if (room.kind == nl::RoomUse::Weather || room.kind == nl::RoomUse::Forum)
        return 0;
    if (room.kind == nl::RoomUse::Computer)
        return 1;
    return (plan.site + plan.level + room.id - 1) % 4;
}

#include "StudyDisplay.inl"

void board(Geometry& g, const nl::TeachingPlan& plan, const nl::StudyRoom& r) {
    const auto& t = g.theme;
    const double a = r.a, mid = r.center(), h = plan.building().rise - 0.194;
    const bool lecture = r.kind == nl::RoomUse::Forum;
    if (r.kind == nl::RoomUse::Lounge) {
        const double x = (r.a + r.b) * 0.5, y = mid + r.side() * 1.26;
        shadow(g, x, y, 0.0, r.width() * 0.79, 1.45);
        g.box(x, y, 0.0, r.width() * 0.68, 0.76, 0.446, t.accent);
        g.box(x, y + r.side() * 0.32, 0.435, r.width() * 0.68, 0.141, 0.525, t.accent);
        for (double sign : {-1.0, 1.0})
            g.box(x + sign * r.width() * 0.31, y, 0.412, 0.139, 0.74, 0.21, t.desk);
        if (plan.oufang())
            g.art(oufangMesh::uv(19), x, plan.innerD() - 0.19, 1.71, 1.57, 0.785, 2, OufangArt);
        else
            g.art(30 + plan.site, x, (plan.innerD() - 0.19) * r.side(), 1.71, 2.44, 1.22, r.side() > 0 ? 2 : 0);
        return;
    }
    if (r.kind == nl::RoomUse::Reading) {
        for (int j : {0, 1}) {
            const double x = j ? r.b - 0.39 : r.a + 0.44;
            const double w = r.depth() * 0.775;
            g.box(x, mid, 0.038, 0.5, w, 2.235, t.door);
            readingShelf(g, r, x, mid, w, j ? -1 : 1);
            for (int n = -1; n <= 1; ++n) {
                double y = mid + w * n / 3.0;
                g.art(10 + (n + j + 3) % 2, x + (j ? -0.253 : 0.253), y, 1.194, w / 3.0 - 0.065, 1.97,
                      j ? 3 : 1);
            }
            for (int k = 0; k < 4; ++k)
                g.box(x, mid, 0.158 + 0.658 * k, 0.56, w, 0.053, t.desk);
            for (int k = 0; k < 4; ++k)
                g.box(x, mid - w * 0.5 + w * k / 3.0, 0.142, 0.548, 0.055, 2.11, t.desk);
        }
        g.art(68 + 141, a + 0.115, mid, 2.67, 1.28, 0.32, 1);
        return;
    }
    if (r.laboratory()) {
        labBench(g, plan, r);
        if (!plan.elective())
            studyMesh::instruments(g, r);
    }
    const double width = lecture ? 8.77 : std::min(5.17, r.depth() - 0.84);
    if (lecture) {
        for (int column = -24; column <= 24; column++)
            g.box(a + 0.052, mid + column * 0.27, 0.0, 0.123, 0.224, h, column % 3 ? t.door : 0x955d3b);
        g.box(a + 1.16, mid, 0.009, 2.11, 10.7, 0.121, Wood);
        g.box(a + 2.193, mid, 0.011, 0.055, 10.71, 0.125, t.base);
        g.art(68 + 157, a + 0.134, mid, 5.62, 4.9, 1.13, 1);
    }
    const double z = lecture ? 0.92 : 0.894;
    const double height = lecture ? 2.68 : 1.393;
    g.box(a + 0.163, mid, z - 0.071, 0.10, width + 0.14, height + 0.128, Charcoal);
    g.box(a + 0.226, mid, z, 0.038, width, height, 0x23433a);
    studyMesh::chalk(g, plan, r, width, z, height);
    for (double sign : {-1.0, 1.0}) {
        g.box(a + 0.248, mid + width * 0.487 * sign, z, 0.025, 0.022, height, Aluminium, Steel);
        g.box(a + 0.21, mid, z + (sign > 0 ? height : -0.048), 0.131, width + 0.09, 0.051, Aluminium, Steel);
    }
    // Leave a clear vertical track for the bottom rail of the screen.
    g.box(a + 0.229, mid, z - 0.061, 0.142, width + 0.173, 0.052, 0x91836e);
    g.box(a + 0.263, mid - 0.796, z - 0.009, 0.071, 0.147, 0.036, 0x895d42);
    g.box(a + 0.282, mid + 0.69, z - 0.009, 0.029, 0.091, 0.018, 0xf4f2ce);
    const double mount = lecture ? 4.66 : std::min(h - 0.32, 2.806);
    g.box(a + 0.36, mid, mount, 0.144, width * 0.84, 0.125, 0xf4f4e9);
    for (double s : {-1.0, 1.0})
        g.box(a + 0.36, mid + s * width * 0.398, mount + 0.103, 0.097, 0.066, h - mount - 0.09, SteelBlue,
              Steel);
    // Projector body, ceiling bracket, lens and tiny status light.
    const double px = a + (lecture ? 6.65 : 3.77);
    g.box(px, mid, mount + 0.16, 0.064, 0.065, h - mount - 0.08, Aluminium, Steel);
    g.box(px, mid, mount + 0.032, 0.35, 0.45, 0.163, 0xe4e3df);
    g.rod({px - 0.17, mid + 0.114, mount + 0.119}, {px - 0.221, mid + 0.114, mount + 0.119}, 0.044, Charcoal,
          Steel, 10, -1, true);
    g.box(px + 0.182, mid - 0.164, mount + 0.094, 0.012, 0.027, 0.024, 0x7cd6bb, Luminous);
    // Teacher's station. Paper notes, monitor, keyboard, gooseneck microphone.
    auto podium = r.lectern();
    const double p = podium.x, q = podium.z, b = lecture ? 0.135 : 0.0;
    shadow(g, p, q, b, 1.26, 1.91);
    g.box(p, q, b, 0.684, 1.16, 0.097, t.base);
    g.box(p, q, b + 0.092, 0.56, 1.051, 0.89, t.door);
    g.box(p + 0.281, q, b + 0.189, 0.023, 0.91, 0.618, t.accent);
    studyMesh::plate(g, plan.site, p, q, b);
    g.box(p, q, b + 0.949, 0.724, 1.217, 0.078, t.desk);
    g.box(p + 0.072, q, b + 1.027, 0.225, 0.47, 0.045, 0x31393b);
    g.paper(261, p + 0.072, q, b + 1.074, 0.453, 0.219, White, nl::halfTurn);
    g.box(p + 0.216, q, b + 1.071, 0.052, 0.445, 0.231, Charcoal);
    if (plan.changwang())
        g.art(changwangMesh::uv(10), p + 0.186, q, b + 1.19, 0.41, 0.21, 3, ChangwangScreen);
    else if (plan.oufang())
        g.art(oufangMesh::uv(nl::oufang::maths(plan.level, r.id) ? 9 : 8), p + 0.186, q, b + 1.19, 0.41, 0.21,
              3, OufangScreen);
    else
        g.art(8, p + 0.186, q, b + 1.19, 0.41, 0.21, 3, Panel);
    g.rod({p + 0.15, q + 0.411, b + 1.03}, {p + 0.07, q + 0.396, b + 1.39}, 0.011, Charcoal);
    g.rod({p + 0.07, q + 0.396, b + 1.39}, {p - 0.044, q + 0.396, b + 1.48}, 0.022, 0x232833);
    g.paper(262, p - 0.083, q - 0.387, b + 1.032, 0.226, 0.298);
    // Acoustic speaker cabinets and cable conduit.
    for (int side : {-1, 1}) {
        const double py = mid + side * (width * 0.5 - 0.227);
        g.box(a + 0.196, py, mount - 0.27, 0.221, 0.3, 0.456, 0x30363b);
        g.art(264, a + 0.31, py, mount - 0.043, 0.26, 0.4, 1, Letter, 0x51555a);
    }
    if (lecture) {
        for (int j = 0; j < 10; ++j) {
            const double x = a + 3.77 + 1.82 * j;
            g.box((x + r.b) * 0.5, 0.0, 0.178 * j, r.b - x, r.depth(), 0.178, j % 2 ? 0xab7851 : 0xb4825b,
                  Matte, false);
            g.box(x + 0.036, 0.0, 0.178 * (j + 1), 0.073, r.depth(), 0.008, 0xe4b875);
            for (double side : {-2.27, 2.27})
                g.box(x - 0.008, side, 0.178 * j + 0.069, 0.027, 0.194, 0.038, 0xffba6e, Luminous);
        }
    }
}
