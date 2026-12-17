// Included after the shared planter and shadow helpers in SchoolRooms.inl.
// Declarations only; the ordinary stairs, lift and windows live in SchoolHall.
void staircase(Geometry&, const nl::TeachingPlan&);
void lift(Geometry&, const nl::TeachingPlan&);
void facade(Geometry&, const nl::TeachingPlan&, int, double, double, bool, double);

namespace changwangMesh {
constexpr uint32 ink = 0x152d3c, frame = 0x263540, brass = 0xe8b359, cyan = 0x71e2c4, shell = 0xb2c2c2,
                 walnut = 0x774837;

UVRect uv(int id) {
    // Six source pixels separate neighbouring panels. The edge colour is
    // extruded into the gutter before the texture is filtered.
    const int first = id < 4 ? 0 : id < 12 ? 4 : id < 14 ? 12 : id < 18 ? 14 : 18;
    const int w = id < 4 ? 1024 : id < 12 ? 512 : id < 14 ? 1024 : id < 18 ? 512 : 256;
    const int h = id < 4 ? 512 : id < 14 ? 256 : id < 18 ? 128 : 64;
    const int row = id < 4 ? 0 : id < 12 ? 1024 : id < 14 ? 1536 : id < 18 ? 1792 : 1920;
    const int x = (id - first) % (2048 / w) * w, y = row + (id - first) / (2048 / w) * h;
    return {(x + 3.5) / 2048.0, (y + 3.5) / 2048.0, (x + w - 3.5) / 2048.0, (y + h - 3.5) / 2048.0};
}

void label(Geometry& g, const nl::TeachingPlan& p, const nl::StudyRoom& room, double x, double y, double h,
           int direction) {
    g.art(uv(nl::changwang::topic(p.level, room.id)), x, y, h, 0.862, 0.222, direction, ChangwangArt);
}

void chalk(Geometry& g, const nl::TeachingPlan& p, const nl::StudyRoom& r, double w, double z, double h) {
    const int id = 12 + ((p.level + r.id + 1) % 2);
    g.art(uv(id), r.a + 0.252, r.center(), z + h * 0.5, w - 0.19, (w - 0.19) * 0.25, 1, ChangwangArt);
}

void keys(Geometry& g, double x, double y, double z) {
    g.box(x, y, z, 0.152, 0.392, 0.019, ink, Steel);
    g.face({x - 0.07, y + 0.191, z + 0.021}, {x - 0.07, y - 0.191, z + 0.021}, {x + 0.07, y - 0.191, z + 0.021},
           {x + 0.07, y + 0.191, z + 0.021}, White, ChangwangArt, uv(33));
}

void station(Geometry& g, const nl::StudyDesk& desk, int place, int index) {
    // The display faces its owner's chair. The spine, vents and cable trough
    // are modelled on the reverse so the view from the lectern is complete.
    const double x = desk.middle.x, z = desk.top;
    const double y = desk.middle.z + (place - (desk.places - 1) * 0.5) * desk.width / desk.places;
    const bool live = index % 17 != 3;
    const uint32 led = live ? cyan : brass;
    g.box(x - 0.139, y, z + 0.763, 0.177, 0.224, 0.025, frame, Steel);
    g.box(x - 0.199, y, z + 0.778, 0.049, 0.059, 0.264, SteelBlue, Steel);
    g.box(x - 0.158, y, z + 0.902, 0.055, 0.586, 0.358, 0x15202a);
    g.box(x - 0.194, y, z + 0.973, 0.036, 0.339, 0.182, frame);
    g.box(x - 0.215, y, z + 1.07, 0.009, 0.077, 0.034, shell, Steel);
    g.art(uv(32), x - 0.188, y, z + 1.203, 0.389, 0.051, 3, ChangwangArt);
    g.box(x - 0.125, y, z + 0.914, 0.008, 0.562, 0.333, 0x080f18);
    if (live)
        g.art(uv(8 + index % 4), x - 0.119, y, z + 1.091, 0.552, 0.291, 1, ChangwangScreen);
    g.box(x - 0.116, y - 0.241, z + 0.909, 0.009, 0.018, 0.006, led, Luminous);
    keys(g, x + 0.137, y + 0.036, z + 0.765);
    g.box(x + 0.126, y - 0.252, z + 0.762, 0.217, 0.156, 0.006, 0x293741);
    g.box(x + 0.129, y - 0.245, z + 0.769, 0.094, 0.059, 0.024, Charcoal);
    g.box(x + 0.113, y - 0.245, z + 0.792, 0.017, 0.009, 0.006, Aluminium, Steel);
    // Front panel and air intake of the small-form-factor workstation.
    g.box(x - 0.043, y + 0.328, z + 0.083, 0.329, 0.143, 0.412, frame);
    g.box(x + 0.124, y + 0.328, z + 0.118, 0.011, 0.121, 0.324, 0x0e202a);
    g.art(uv(32), x + 0.131, y + 0.328, z + 0.211, 0.098, 0.137, 1, ChangwangArt);
    g.box(x + 0.131, y + 0.351, z + 0.388, 0.008, 0.017, 0.017, led, Luminous);
    g.box(x + 0.134, y + 0.328, z + 0.336, 0.009, 0.073, 0.012, shell, Steel);
    // Data and power leads feed the continuous raceway under the back edge.
    g.box(x - 0.281, y, z + 0.564, 0.044, desk.width / desk.places - 0.004, 0.072, ink, Steel);
    const FVector bend(x - 0.273, y + 0.081, z + 0.779);
    g.rod({x - 0.207, y + 0.082, z + 0.988}, bend, 0.006, ink, Matte, 4);
    g.rod(bend, {x - 0.292, y + 0.146, z + 0.584}, 0.006, ink, Matte, 4);
}

void patch(Geometry& g, double x, double y, double z, double width, double height, int direction,
           int sequence) {
    const double sign = direction == 1 ? 1.0 : -1.0;
    g.box(x, y, z, 0.377, width, height, 0x162532, Steel);
    for (double s : {-1.0, 1.0}) {
        g.box(x + 0.201 * sign, y + s * (width * 0.5 - 0.028), z + 0.027, 0.059, 0.041, height - 0.054, frame,
              Steel);
        g.box(x + 0.237 * sign, y + s * (width * 0.5 - 0.028), z + 0.244, 0.026, 0.017, 0.245, Aluminium,
              Steel);
    }
    const double pitch = (height - 0.149) / 8.0;
    for (int j = 0; j < 8; ++j) {
        const double h = z + 0.085 + pitch * (j + 0.5);
        g.box(x + 0.196 * sign, y, h - pitch * 0.427, 0.039, width - 0.089, pitch * 0.848,
              j % 2 ? Charcoal : SteelBlue, Steel);
        g.art(uv(j % 3 ? 31 : 32), x + 0.218 * sign, y, h, width - 0.144, pitch * 0.694, direction,
              ChangwangArt);
        g.box(x + 0.221 * sign, y - width * 0.5 + 0.056, h - 0.018, 0.012, 0.019, 0.033,
              (j + sequence) % 5 ? cyan : brass, Luminous);
    }
    // Short hanging patch leads, with a slack loop below the two plugs.
    constexpr uint32 colours[] = {0xe5a52a, 0x4498c6, 0x63ab96, 0xd05b46};
    for (int j = 0; j < 5; ++j) {
        const uint32 col = colours[(j + sequence) % 4];
        const double u = y + width * (j - 2) * 0.118;
        const double h = z + 0.081 + pitch * (4.5 + (j + sequence) % 3);
        const double delta = width * (j % 2 == 0 ? 0.168 : -0.143);
        for (int end = 0; end <= 1; ++end)
            g.box(x + sign * 0.229, u + delta * end, h - 2 * pitch * end - 0.017, 0.04, 0.034, 0.036, col,
                  Steel);
        FVector prev(x + sign * 0.247, u, h);
        for (int k = 1; k <= 7; ++k) {
            const double t = k / 7.0, wave = std::sin(nl::halfTurn * t);
            const FVector point(x + sign * (0.247 + 0.027 * wave), u + delta * t,
                                h - 2 * pitch * t - 0.203 * wave);
            g.rod(prev, point, 0.009, col, Matte, 4);
            prev = point;
        }
    }
}

void racks(Geometry& g, const nl::StudyRoom& room) {
    const double x = room.b - 0.333, y = room.center();
    // The preceding labBench has already installed the cabinets and worktop.
    for (int s : {-1, 1}) {
        patch(g, x, y + s * 2.186, 0.954, 0.748, 1.706, 3, room.id + s);
        patch(g, x, y + s * 1.441, 0.954, 0.718, 1.481, 3, room.id - s);
        g.box(x, y + s * 1.441, 2.453, 0.311, 0.626, 0.087, Charcoal, Steel);
        g.box(x - 0.153, y + s * 1.437, 2.476, 0.029, 0.299, 0.032, cyan, Luminous);
    }
    g.box(x + 0.094, y, 1.28, 0.207, 2.068, 1.13, ink, Steel);
    g.art(uv(room.id % 2 ? 11 : 9), x - 0.017, y, 1.851, 1.96, 1.006, 3, ChangwangScreen);
    g.box(x + 0.068, y, 2.433, 0.192, 1.017, 0.221, frame);
    g.art(uv(17), x - 0.032, y, 2.544, 0.86, 0.211, 3, ChangwangArt);
    g.box(x + 0.126, y, 1.006, 0.083, 1.972, 0.092, Charcoal);
    for (int j = 0; j < 4; ++j) {
        const double offset = y + (j - 1.5) * 0.451;
        g.box(x - 0.034, offset, 0.958, 0.293, 0.399, 0.167, shell, Steel);
        g.art(uv(31), x - 0.188, offset, 1.051, 0.353, 0.096, 3, ChangwangArt);
    }
}

void print(Geometry& g, int id, double x, double y, double h, double width, int face, bool light = false) {
    const double s = (face < 2 ? 1.0 : -1.0);
    const bool along = face % 2 != 0;
    const double height = width * (id < 12 ? 0.5 : 0.25);
    g.box(x, y, h - height * 0.5 - 0.043, along ? 0.072 : width + 0.086, along ? width + 0.086 : 0.072,
          height + 0.086, frame, Steel);
    g.art(uv(id), x + (along ? s * 0.042 : 0.0), y + (along ? 0.0 : s * 0.042), h, width, height, face,
          light ? ChangwangScreen : ChangwangArt);
}

void auditorium(Geometry& g, const nl::StudyRoom& r, double h) {
    const double y = r.center();
    // Alternating acoustic slats and narrow downlights enclose the board.
    for (int side : {-1, 1}) {
        for (int j = 0; j < 9; ++j) {
            const double v = y + side * (2.723 + j * 0.151);
            g.box(r.a + 0.151, v, 0.058, 0.128, 0.104, h - 0.193, j % 3 ? walnut : 0x995937);
            if (j % 5 == 0)
                g.box(r.a + 0.217, v, 0.184, 0.011, 0.016, h - 0.419, brass, Luminous);
        }
        print(g, side < 0 ? 7 : 6, r.b - 0.147, y + 2.079 * side, 1.719, 2.611, 3);
        for (int j = 0; j < 6; ++j) {
            const double x = r.a + 1.128 + 2.451 * j;
            g.box(x, y + side * 3.167, h - 0.252, 0.294, 1.683, 0.241, walnut);
            g.box(x, y + side * 3.167, h - 0.278, 0.114, 1.458, 0.027, 0xffdfad, Luminous);
        }
        // Repeat the wood fascia at the sides of the rear wall. Keep the
        // centre clear for the shared animated clock and its two hands.
        for (int k = 0; k < 21; ++k) {
            const double z = y + side * (0.521 + 0.166 * k);
            g.box(r.b - 0.093, z, 0.041, 0.041, 0.128, h - 0.243, k % 3 ? 0x905938 : walnut);
        }
    }
    // Offset the title from the centreline so that the projector never
    // obscures it when viewed from the rear of the hall.
    const double title = y + 1.508;
    g.box(r.a + 0.186, title, 2.996, 0.156, 2.073, 0.463, ink);
    g.art(uv(16), r.a + 0.271, title, 3.229, 1.834, 0.41, 1, ChangwangArt);
    for (double s : {-0.91, 0.91})
        g.box(r.a + 0.15, title + s, 3.424, 0.081, 0.073, h - 3.424, SteelBlue, Steel);
}

void room(Geometry& g, const nl::TeachingPlan& p, const nl::StudyRoom& r) {
    const int side = r.side(), dir = side < 0 ? 0 : 2;
    const double y = r.gallery(), x = r.a + 0.56 * r.width(), h = p.building().rise - 0.176;
    const int topic = nl::changwang::topic(p.level, r.id);
    const bool talk = topic == nl::changwang::lecture;
    const bool weather = topic == nl::changwang::weather;
    const int panel = talk ? 7 : weather ? 5 : topic == nl::changwang::network ? 6 : 4;
    // The printed panel and the observation strip face different parts of
    // the room. Both keep clear of the parked sliding leaves and thresholds.
    print(g, panel, x, y - side * 0.121, 1.614, 2.398, dir, true);
    print(g,
          talk                              ? 4
          : weather                         ? 10
          : topic == nl::changwang::network ? 11
                                            : 6,
          x, y + side * 0.124, 1.594, 2.18, side > 0 ? 0 : 2);
    g.box(x, y + side * 0.128, 2.346, 3.111, 0.075, 0.544, g.theme.base);
    g.box(x, y + side * 0.178, 2.395, 3.02, 0.039, 0.442, 0x9ab6ba, Steel);
    for (int k = -1; k <= 1; ++k)
        g.box(x + k * 0.76, y + side * 0.21, 2.357, 0.044, 0.038, 0.506, frame);
    g.art(68 + 156, r.door, y + side * 0.142, 2.78, 0.87, 0.217, side > 0 ? 0 : 2, Panel);
    if (weather) {
        print(g, 15, x, y - side * 0.13, 2.759, 2.261, dir, true);
        for (int s : {-1, 1})
            g.box(x + 1.378 * s, y - side * 0.136, 0.973, 0.039, 0.048, 1.345, cyan, Luminous);
    }
    if (talk)
        auditorium(g, r, h);
    if (r.laboratory()) {
        // A suspended cable ladder follows the line of workstations without
        // cutting across the retracting screen or the ceiling projector.
        for (double s : {-1.0, 1.0}) {
            const double v = r.center() + s * 3.29;
            for (double k : {-0.106, 0.106})
                g.box((r.a + r.b) * 0.5, v + k, h - 0.34, r.width() - 0.683, 0.029, 0.106, frame, Steel);
            for (double u = r.a + 0.51; u < r.b - 0.4; u += 0.632)
                g.box(u, v, h - 0.342, 0.036, 0.215, 0.019, Aluminium, Steel);
            for (int i = -1; i <= 1; ++i) {
                const double u = v + i * 0.054;
                g.rod({r.a + 0.329, u, h - 0.298}, {r.b - 0.351, u, h - 0.298}, 0.024,
                      i < 0 ? brass
                      : i   ? SteelBlue
                            : g.theme.accent,
                      Matte, 6);
            }
            for (double u = r.a + 0.65; u < r.b - 0.23; u += 2.53)
                g.box(u, v, h - 0.313, 0.027, 0.033, 0.312, Aluminium, Steel);
        }
    }
}

void tower(Geometry& g, double x, double y) {
    // A scale model of the mast on the far side of the north wing. Keep
    // the cabin, both overhanging decks and the jointed cover distinctive.
    g.box(x, y, 0.65, 0.526, 0.798, 0.078, shell);
    for (int i = 0; i < 5; ++i)
        g.box(x, y - 0.245 - i * 0.046, 0.719, 0.28, 0.055, 0.072 - 0.011 * i, shell);
    g.box(x, y, 0.721, 0.226, 0.226, 0.891, 0xf4eeda);
    g.box(x + 0.115, y, 0.847, 0.016, 0.055, 0.709, ink);
    for (int j = 0; j < 12; ++j)
        g.box(x + 0.123, y, 0.857 + 0.058 * j, 0.008, 0.061, 0.006, Aluminium, Steel);
    for (double z : {1.596, 1.707, 1.831})
        g.box(x, y, z, 0.364, 0.364, 0.022, Aluminium, Steel);
    g.box(x, y, 1.613, 0.297, 0.297, 0.094, shell);
    g.box(x, y, 1.728, 0.276, 0.276, 0.111, SteelBlue);
    for (double s : {-1.0, 1.0})
        for (int j = -2; j <= 2; ++j) {
            g.box(x + 0.139 * s, y + 0.062 * j, 1.723, 0.014, 0.012, 0.111, Aluminium, Steel);
            g.box(x + 0.062 * j, y + 0.139 * s, 1.723, 0.012, 0.014, 0.111, Aluminium, Steel);
        }
    // Frustum rings approximate the small physical sphere without pole seams.
    for (int i = -6; i < 6; ++i) {
        const double a = i * nl::tau / 24.0, b = (i + 1) * nl::tau / 24.0;
        g.rod({x, y, 1.988 + 0.189 * std::sin(a)}, {x, y, 1.988 + 0.189 * std::sin(b)},
              std::max(0.002, 0.189 * std::cos(a)), i % 3 ? 0xe4e7e7 : 0xcad5d2, Matte, 20,
              std::max(0.002, 0.189 * std::cos(b)));
    }
}

void exhibit(Geometry& g, const nl::TeachingPlan& p, int side) {
    const auto q = nl::changwang::cabinet;
    const double x = side * q.x, y = q.z;
    const int dir = side < 0 ? 1 : 3;
    shadow(g, x, y, 0.0, 1.067, 2.693);
    g.box(x, y, 0.015, 0.564, 2.018, 0.149, ink, Steel);
    g.box(x, y, 0.162, 0.636, 2.135, 0.431, g.theme.door);
    g.box(x, y, 0.578, 0.667, 2.168, 0.074, shell, Steel);
    g.box(x + 0.269 * side, y, 0.627, 0.082, 2.123, 1.64, ink);
    g.box(x, y, 2.202, 0.654, 2.149, 0.123, frame, Steel);
    g.box(x - side * 0.05, y, 2.194, 0.123, 2.027, 0.02, 0xf3d6aa, Luminous);
    for (double s : {-1.0, 1.0}) {
        g.box(x, y + s * 1.046, 0.607, 0.623, 0.036, 1.668, frame, Steel);
        g.box(x - side * 0.251, y + s * 1.041, 0.664, 0.025, 0.049, 1.545, brass, Steel);
    }
    if (side < 0) {
        tower(g, x, y - 0.496);
        print(g, p.level % 2 ? 4 : 5, x - 0.188, y + 0.467, 1.524, 0.916, dir, true);
        for (int k = 0; k < 7; ++k) {
            constexpr int readings[] = {8, 10, 14, 17, 14, 13, 11};
            const double h = readings[k] * 0.031;
            g.box(x + 0.046, y + 0.139 + k * 0.111, 0.655, 0.131, 0.082, h, k == 3 ? brass : 0x4baba8);
        }
    } else {
        patch(g, x, y - 0.476, 0.676, 0.926, 1.462, dir, 2);
        patch(g, x, y + 0.476, 0.676, 0.926, 1.462, dir, 3);
    }
    g.box(x - side * 0.302, y, 0.654, 0.012, 2.034, 1.538, 0x9ed3d7, Window);
    g.art(uv(side < 0 ? 28 : 29), x - side * 0.321, y, 0.347, 1.202, 0.293, dir, ChangwangArt);
}

void terminal(Geometry& g, int side) {
    const auto q = nl::changwang::terminal;
    const double x = side * q.x, y = q.z;
    shadow(g, x, y, 0.007, 0.97, 1.54);
    g.box(x, y, 0.013, 0.552, 0.896, 0.114, ink, Steel);
    g.box(x + 0.067 * side, y, 0.118, 0.391, 0.768, 0.837, g.theme.accent);
    g.box(x - side * 0.154, y, 0.182, 0.032, 0.658, 0.718, frame);
    for (int i = 0; i < 4; ++i)
        g.box(x - side * 0.172, y, 0.246 + 0.06 * i, 0.017, 0.445, 0.018, shell);
    g.box(x, y, 0.95, 0.653, 1.02, 0.075, shell);
    g.box(x + 0.098 * side, y, 1.022, 0.081, 0.187, 0.509, Aluminium, Steel);
    print(g, side < 0 ? 10 : 11, x + 0.015 * side, y, 1.472, 0.906, side < 0 ? 1 : 3, true);
    keys(g, x - 0.192 * side, y, 1.026);
    g.box(x + 0.072 * side, y + 0.459, 1.021, 0.137, 0.084, 0.075, Charcoal);
    g.box(x + 0.072 * side, y + 0.459, 1.093, 0.079, 0.049, 0.009, cyan, Luminous);
}

void exitDoor(Geometry& g, const nl::TeachingPlan& p) {
    const double d = p.innerD(), h = p.building().rise;
    const auto& t = g.theme;
    for (int s : {-1, 1}) {
        g.box(s * 2.469, d + 0.112, 0.0, 1.49, 0.223, h, t.wall);
        g.box(s * 2.469, d + 0.009, 0.001, 1.493, 0.042, 0.124, t.base);
        for (int j = 0; j < 9; ++j)
            g.box(s * (1.846 + 0.143 * j), d - 0.033, 0.127, 0.062, 0.062, h - 0.192, j % 3 ? walnut : t.door);
    }
    // The door is aligned with the 3.48 m glass entrance baked into the
    // upper landing. Use a short glazed recess so the reverse view has depth.
    g.box(0.0, d + 0.115, 2.856, 3.501, 0.231, h - 2.856, t.wall);
    g.box(0.0, d + 0.111, 0.056, 3.445, 0.025, 2.796, 0xa0c4d1, Window);
    g.box(0.0, d + 1.142, -0.15, 3.446, 2.348, 0.141, t.floor, Flooring);
    g.box(0.0, d + 2.295, 0.0, 3.49, 0.048, 2.961, 0xaac8cf);
    for (int s : {-1, 1})
        g.box(s * 1.761, d + 1.199, 0.0, 0.096, 2.258, 2.909, t.trim);
    g.box(0.0, d + 1.172, 2.834, 3.476, 2.24, 0.12, t.trim);
    for (int j = -7; j <= 7; ++j)
        g.box(j * 0.221, d + 1.61, 0.011, 0.026, 0.027, 1.055, Aluminium, Steel);
    for (double z : {0.184, 0.898, 1.056})
        g.box(0.0, d + 1.61, z, 3.446, 0.054, 0.049, Aluminium, Steel);
    for (int j = -2; j <= 2; ++j)
        g.box(j * 0.85, d + 0.068, 0.0, 0.071, 0.165, 2.861, Charcoal, Steel);
    for (double z : {0.045, 1.131, 2.213, 2.791})
        g.box(0.0, d + 0.076, z, 3.49, 0.174, 0.063, Charcoal, Steel);
    for (double s : {-1.0, 1.0})
        g.box(s * 0.131, d - 0.076, 0.816, 0.041, 0.085, 0.654, Aluminium, Steel);
    print(g, 27, 0.0, d - 0.046, 2.511, 1.248, 2, true);
    g.box(0.0, d - 0.597, 0.011, 3.469, 1.136, 0.016, t.accent, Flooring);
    for (int j = 0; j < 11; ++j)
        g.box(0.0, d - 0.103 - 0.101 * j, 0.026, 3.411, 0.012, 0.004, 0x57787b, Flooring);
}

void hanging(Geometry& g, double x, double y, double z, double width, int front, int reverse, bool across) {
    const auto& t = g.theme;
    const double h = width * 0.25;
    const int dir = across ? 0 : 1;
    for (int s : {-1, 1}) {
        const double a = x + (across ? 0.404 * s * width : 0.0), b = y + (across ? 0.0 : 0.404 * s * width);
        g.box(a, b, z + h * 0.5, 0.033, 0.034, 3.56 - z - h * 0.5, Aluminium, Steel);
    }
    g.box(x, y, z - 0.5 * h - 0.036, across ? width + 0.079 : 0.106, across ? 0.106 : width + 0.079, h + 0.072,
          t.base, Steel);
    for (int s : {-1, 1})
        g.art(uv(s > 0 ? front : reverse), x + (across ? 0.0 : 0.056 * s), y + (across ? 0.056 * s : 0.0), z,
              width, h, dir + (s > 0 ? 0 : 2), ChangwangScreen);
}

void wing(Geometry& g, const nl::TeachingPlan& p) {
    const double w = p.innerW(), d = p.innerD(), h = p.building().rise;
    const bool entry = p.level == p.entranceLevel();
    const auto& t = g.theme;
    facade(g, p, -1, -w, w, false, 0.0);
    g.box(0.0, -d - 0.253, 0.0, 2 * w, 0.052, h, 0xb4cdd2);
    facade(g, p, 1, -w, p.stairEnd(), true, 0.0);
    if (entry) {
        facade(g, p, 1, p.stairEnd(), -3.21, false, 0.0);
        facade(g, p, 1, 3.21, w, false, 0.0);
        exitDoor(g, p);
        for (int s : {-1, 1})
            g.box((w + 3.21) * 0.5 * s, d + 0.264, 0.0, w - 3.21, 0.062, h, 0xb4cdd2);
    } else {
        facade(g, p, 1, p.stairEnd(), w, false, 0.0);
        g.box(0.0, d + 0.269, 0.0, 2 * w, 0.065, h, 0xb4cdd2);
    }
    for (int side : {-1, 1}) {
        g.box(side * (w + 0.113), 0.0, 0.0, 0.226, 2.0 * d, h, t.wall);
        if (side > 0)
            print(g, 4, w - 0.091, 0.0, 1.747, 2.827, 3, true);
        exhibit(g, p, side);
        terminal(g, side);
        if (entry) {
            const double x = 2.54 * side, y = d * 0.615;
            g.box(x, y, 0.0, 0.385, 0.384, h, t.wall);
            g.box(x, y, 0.008, 0.408, 0.411, 1.081, t.accent);
            g.box(x, y, 1.081, 0.426, 0.428, 0.049, brass, Steel);
            g.box(x, y, h - 0.521, 0.462, 0.473, 0.368, t.base, Steel);
            for (int s : {-1, 1})
                g.art(53, x, y + s * 0.201, 1.832, 0.33, 0.496, s > 0 ? 0 : 2);
        }
        // Continuous twin inlays leave the clear path to the cross-corridor
        // visible from the entrance, the corridor and both kiosk positions.
        g.box(side * 1.583, d * 0.51, 0.005, 0.066, d - 0.23, 0.004, t.accent, Flooring);
        g.box(side * 1.656, d * 0.51, 0.005, 0.014, d - 0.24, 0.004, brass, Steel);
        for (int j = 0; j < 8; ++j)
            g.box(side * (1.586 + 0.174 * j), d * 0.585, h - 0.298, 0.097, d * 0.83, 0.119,
                  j % 3 ? t.door : walnut);
        g.box(side * 1.421, d * 0.585, h - 0.302, 0.057, d * 0.823, 0.028, 0xffe6b2, Luminous);
    }
    // A suspended wayfinding board is readable in both directions. The front
    // face is readable when arriving and the reverse on the way to the door.
    hanging(g, 0.0, 2.224, 2.876, 2.572, 14, entry ? 27 : 17, true);
    hanging(g, -11.05, 0.0, 2.924, 1.902, 26, entry ? 27 : 30, false);
    hanging(g, 11.781, 0.0, 2.924, 1.902, 26, 17, false);
    lift(g, p);
    staircase(g, p);
}
} // namespace changwangMesh
