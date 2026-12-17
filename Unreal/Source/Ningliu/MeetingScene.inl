// Included after the teaching mesh builder. Metres east, south and up.
// Keep the entire walk rectangle in Conduct::step clear of furniture.
namespace {
namespace meeting {
using namespace teaching;
constexpr nl::TeachingSite Site{"Meeting", {-1400.0, 0.0}, 0.0, 7.4, 9.8, 180.0, 3.34, 1, 0.0, 0.0, false};
constexpr double Top = 0.776, Sheet = Top + 0.019, Front = -0.578, DeskY = Front - 0.399;
constexpr uint32 Navy = 0x17375b, Blue = 0x245e94, Pine = 0x1f5650, Oak = 0xb57845, Walnut = 0x69442e,
                 Brass = 0xc6a164, Pearl = 0xe8e3d6, Black = 0x232c34;

FVector world(double x, double y, double h) {
    return FNLScene::World(Site.world({x, y}), Site.base + h);
}

// The two wide wall signs share tiles 268 and 269. The four shorter
// legends read down tile 270, with a gutter to keep the type crisp.
void legend(Geometry& g, int row, double x, double y, double z, double width, double height) {
    const bool large = row < 2;
    const double u = large ? 2048.0 : 2560.0, v = 3840.0 + (large ? row * 128.0 : (row - 2) * 64.0);
    const UVRect uv{(u + 3) / 4096.0, (v + 3) / 4096.0, (u + (large ? 509.0 : 253.0)) / 4096.0,
                    (v + (large ? 125.0 : 61.0)) / 4096.0};
    const FVector p(x, y, z), r(width * 0.5, 0, 0), h(0, 0, height * 0.5);
    g.face(p - r + h, p + r + h, p + r - h, p - r - h, White, Panel, uv);
}

void shell(Geometry& g, bool blue, bool daylight) {
    const auto wall = blue ? 0xdbe4eb : 0xf2e5cb, trim = blue ? 0x69879a : 0x684934,
               base = blue ? 0xb1c3ce : 0x865d40;
    g.box(0, 1.3, -0.177, 7.68, 10.0, 0.167, base);
    if (blue) {
        for (int i = -5; i <= 5; ++i)
            for (int j = -5; j <= 8; ++j)
                g.box(i * 0.7, j * 0.7, -0.011, 0.695, 0.695, 0.011, (i + j) % 2 ? 0xd3dce0 : 0xcdd8df,
                      Flooring, false);
    } else {
        constexpr uint32 grain[] = {0xc7945c, 0xc08955, 0xb37d4e, 0xc8915f, 0xbd8551};
        for (int j = -18; j < 31; ++j)
            for (int i = -3; i < 3; ++i)
                g.box((i + 0.5 + j % 3 * 0.29) * 1.79, j * 0.213, -0.011, 1.787, 0.211, 0.011,
                      grain[(i * 23 + j * 7 + 215) % 5], Flooring, false);
    }
    g.box(0, 1.3, 3.34, 7.64, 9.94, 0.18, blue ? 0xe1e7ec : 0xf1e6d1);
    for (double y : {-3.6, 6.2}) {
        g.box(0, y, 0.0, 7.68, 0.2, 3.34, wall);
        g.box(0, y, 0.0, 7.6, 0.248, 0.134, trim);
        g.box(0, y, 3.18, 7.6, 0.28, 0.159, base);
    }
    for (double s : {-1.0, 1.0}) {
        g.box(3.8 * s, 1.3, 0.0, 0.2, 9.8, 3.34, wall);
        g.box(3.8 * s, 1.3, 0.0, 0.246, 9.8, 0.137, trim);
        g.box(3.8 * s, 1.3, 0.13, 0.228, 9.8, 0.802, blue ? 0xb6cdda : 0xc7ac88);
        g.box(3.8 * s, 1.3, 0.925, 0.255, 9.8, 0.048, trim);
        g.box(3.8 * s, 1.3, 3.18, 0.345, 9.8, 0.162, base);
        // Deep sills, slats and mullions in front of diffusing glass.
        for (double center : {-1.76, 1.94}) {
            g.box(s * 3.657, center, 1.04, 0.092, 2.83, 1.91, trim);
            g.box(s * 3.599, center, 1.108, 0.027, 2.694, 1.78, daylight ? 0xc4dded : 0x293b56,
                  daylight ? Luminous : Matte);
            for (int k = 0; k < 16; ++k)
                g.box(s * 3.574, center, 1.13 + 0.111 * k, 0.047, 2.7, 0.031, blue ? 0xbdcdd6 : 0xe3d3b4);
            for (double off : {-0.674, 0.0, 0.674})
                g.box(s * 3.54, center + off, 1.087, 0.068, 0.032, 1.81, Pearl);
            g.box(s * 3.574, center, 1.033, 0.279, 2.96, 0.069, Pearl);
        }
    }
    for (int i = -4; i <= 4; ++i)
        g.box(i * 0.842, 1.3, 3.325, 0.021, 9.62, 0.014, trim);
    for (int j = -3; j < 8; ++j)
        g.box(0, j * 0.842, 3.323, 7.42, 0.016, 0.017, trim);
    for (double x : {-2.0, 0.0, 2.0})
        for (double y : {-1.98, 0.84, 3.62}) {
            g.box(x, y, 3.261, 1.295, 0.405, 0.075, Aluminium, Steel);
            g.box(x, y, 3.249, 1.22, 0.356, 0.015, blue ? 0xe5f6ff : 0xffe5be, Luminous);
        }
    // The visual queue line lies at the actual prompt boundary.
    if (blue) {
        for (double x : {-1.186, 1.186})
            g.box(x, 1.64, 0.002, 0.055, 4.15, 0.003, Blue);
        g.box(0, 0.38, 0.002, 1.76, 0.063, 0.003, 0xe5a137);
        for (double y : {0.8, 1.63})
            for (double s : {-1.0, 1.0}) {
                FVector a(0, y, 0.005), b(s * 0.218, y + 0.157, 0.005);
                if (s < 0)
                    std::swap(a, b);
                g.face(a, b, b + FVector(0, 0.067, 0), a + FVector(0, 0.067, 0), Blue);
            }
    } else {
        g.box(0, 0.056, 0.001, 1.82, 1.144, 0.004, Walnut);
        g.box(0, 0.056, 0.005, 1.759, 1.08, 0.001, 0xc9a673);
        g.box(0, 0.056, 0.006, 1.713, 1.034, 0.001, 0x43645b);
        for (int i = -9; i <= 9; ++i)
            for (double s : {-0.42, 0.42})
                g.box(0.085 * i, 0.056 + s, 0.007, 0.041, 0.018, 0.001, 0xb89666);
    }
}

void binders(Geometry& g, double x, double y, double z, int n, bool blue) {
    constexpr uint32 books[] = {0x41635a, 0xb96844, 0x916e4b, 0x304c62, 0xdbb269, 0x754341};
    for (int j = 0; j < n; ++j) {
        double a = x + 0.076 * j, b = y + 0.009 * (j * 3 % 5), h = 0.30 + 0.009 * ((j * 5) % 8);
        g.box(a, b, z, 0.071, 0.241, h, blue ? (j / 3 % 2 ? Blue : 0x7695a5) : books[(j * 5) % 6]);
        g.box(a, b + 0.124, z + h - 0.136, 0.051, 0.006, 0.107, Pearl);
        g.box(a, b + 0.128, z + h - 0.075, 0.037, 0.003, 0.007, Charcoal);
        g.rod({a, b + 0.12, z + 0.051}, {a, b + 0.126, z + 0.051}, 0.013, Black, Steel, 8, -1.0, true);
    }
}

void files(Geometry& g, double x, double y, double z, double w, bool blue) {
    const uint32 frame = blue ? SteelBlue : Walnut, panel = blue ? 0xc1cbd1 : 0xa7774e;
    shadow(g, x, y, z, w + 0.9, 1.08);
    g.box(x, y, z + 0.042, w, 0.464, 0.794, frame);
    g.box(x, y, z + 0.836, w + 0.05, 0.502, 0.036, blue ? 0x8499a9 : Oak);
    const int count = int(w / 0.46) + 1;
    for (int j = 0; j < count; ++j) {
        double a = x + w * ((j + 0.5) / count - 0.5);
        g.box(a, y + 0.238, z + 0.072, w / count - 0.011, 0.035, 0.749, panel);
        g.box(a, y + 0.266, z + 0.663, 0.129, 0.036, 0.023, blue ? SteelBlue : Brass, Steel);
    }
}

void timepiece(Geometry& g, double x, double y, double z, double time, bool blue) {
    g.rod({x, y - 0.048, z}, {x, y, z}, 0.243, blue ? SteelBlue : Walnut, Matte, 36, -1.0, true);
    g.rod({x, y, z}, {x, y + 0.009, z}, 0.224, Pearl, Matte, 36, -1.0, true);
    // Clip the square atlas face to the circular bezel.
    const auto uv = tile(260);
    const FVector center(x, y + 0.013, z);
    for (int j = 0; j < 32; ++j) {
        auto point = [](int k) {
            double a = nl::tau * k / 32.0;
            return FVector(std::sin(a), 0.0, std::cos(a));
        };
        const FVector a = point(j), b = point(j + 1);
        auto& section = g.sets[Letter];
        const int start = section.ProcVertexBuffer.Num();
        g.face(center + a * 0.222, center + b * 0.222, center, center, White, Letter, uv);
        for (int k = 0; k < 4; ++k) {
            auto& v = section.ProcVertexBuffer[start + k];
            const auto d = k == 0 ? a : k == 1 ? b : FVector::ZeroVector;
            v.UV0 = {nl::mix(uv.l, uv.r, 0.5 + 0.5 * d.X), nl::mix(uv.t, uv.b, 0.5 - 0.5 * d.Z)};
        }
    }
    for (int j = 0; j < 2; ++j) {
        double a = time * nl::tau / (j ? 60.0 : 720.0), r = j ? 0.165 : 0.107;
        g.rod({x, y + 0.017, z}, {x + r * std::sin(a), y + 0.017, z + r * std::cos(a)}, j ? 0.006 : 0.009,
              Charcoal);
    }
    g.rod({x, y + 0.018, z}, {x, y + 0.027, z}, 0.015, 0xb84b3a, Matte, 9, -1.0, true);
}

void waitingSeats(Geometry& g, double side, bool blue) {
    const double x = side * 3.207;
    const uint32 frame = blue ? SteelBlue : Walnut, cushion = blue ? 0x3c719d : 0x527067;
    shadow(g, x, 1.54, 0.0, 1.35, 3.71);
    for (double y : {0.644, 2.436}) {
        g.box(x, y, 0.017, 0.598, 0.099, 0.042, frame, Steel);
        g.box(x, y, 0.041, 0.099, 0.096, 0.334, frame, Steel);
        g.box(x, y, 0.398, 0.588, 0.072, 0.263, frame);
    }
    g.box(x, 1.54, 0.334, 0.135, 2.01, 0.076, frame, Steel);
    for (int k = -1; k <= 1; ++k) {
        const double y = 1.54 + k * 0.594;
        g.box(x, y, 0.402, 0.567, 0.575, 0.097, cushion);
        g.box(x + side * 0.252, y, 0.474, 0.11, 0.575, 0.483, cushion);
        if (blue)
            g.art(264, x + side * 0.19, y, 0.745, 0.49, 0.337, side < 0 ? 1 : 3, Letter, 0x5e90b3);
        else
            g.box(x + side * 0.199, y, 0.687, 0.019, 0.507, 0.019, 0xb6ab7a);
    }
}

void backdrop(Geometry& g, bool blue, double time) {
    const uint32 metal = blue ? Aluminium : Brass;
    const double w = blue ? 3.41 : 2.51;
    if (blue) {
        g.box(0, -3.454, 0.0, 7.36, 0.088, 1.07, Blue);
        g.box(0, -3.394, 1.067, 7.36, 0.059, 0.043, Aluminium, Steel);
        for (int j = -3; j <= 3; ++j) {
            g.box(j * 1.047, -3.44, 1.11, 1.041, 0.109, 2.055, 0xc6d5df);
            g.box(j * 1.047, -3.376, 3.08, 0.992, 0.031, 0.031, 0x9cd7fa, Luminous);
        }
        files(g, -2.61, -3.048, 0.0, 1.54, true);
        files(g, 2.61, -3.048, 0.0, 1.54, true);
        binders(g, 2.028, -3.01, 0.872, 8, true);
        binders(g, -2.466, -3.04, 0.872, 6, true);
        g.box(-2.73, -3.344, 1.431, 0.883, 0.063, 1.208, Blue);
        g.art(271, -2.73, -3.31, 2.033, 0.84, 1.16, 0);
        timepiece(g, 2.573, -3.329, 2.175, time, true);
        // A brochure ledge and floor planter beside the queue.
        files(g, -2.466, -1.017, 0.0, 1.763, true);
        for (int j = 0; j < 3; ++j) {
            const double x = -2.936 + j * 0.343;
            g.box(x, -1.11, 0.876, 0.271, 0.016, 0.371, 0x96afba, Steel);
            g.art(j == 1 ? 271 : 273, x, -1.093, 1.062, 0.237, 0.34, 0);
            g.box(x, -1.048, 0.877, 0.279, 0.136, 0.096, Blue);
            g.box(x, -1.047, 0.969, 0.275, 0.139, 0.009, Aluminium, Steel);
        }
        planter(g, -1.808, -1.029, 0.872, 0.413);
        planter(g, -3.356, -0.343, 0.0, 0.97);
    } else {
        g.box(0, -3.43, 0.0, 2.963, 0.136, 3.16, Walnut);
        for (int k = -12; k <= 12; ++k)
            g.box(k * 0.117, -3.332, 0.02, 0.096, 0.064, 3.137, k % 3 ? Oak : 0xa96f41);
        files(g, 0.0, -2.974, 0.0, 2.924, false);
        g.box(0.04, -3.029, 0.873, 0.943, 0.066, 0.628, Walnut);
        g.box(0.04, -2.989, 0.89, 0.899, 0.023, 0.59, Pearl);
        g.art(275, 0.04, -2.974, 1.188, 0.811, 0.525, 0);
        planter(g, 0.98, -2.979, 0.872, 0.483);
        binders(g, -1.33, -2.941, 0.872, 7, false);
        // Wide bookcase with raised spines and a pin board opposite.
        files(g, -2.46, -3.001, 0.0, 1.726, false);
        g.box(-2.46, -3.165, 0.872, 1.726, 0.161, 1.665, Walnut);
        g.art(11, -2.46, -3.08, 1.69, 1.663, 1.601, 0, Letter);
        for (double k : {-3.297, -2.46, -1.623})
            g.box(k, -3.004, 0.871, 0.058, 0.483, 1.657, Oak);
        for (int k = 0; k < 4; ++k)
            g.box(-2.46, -2.988, 0.871 + k * 0.537, 1.748, 0.52, 0.045, Oak);
        for (int k = 0; k < 3; ++k)
            binders(g, k == 1 ? -3.193 : -2.351, -2.941, 0.916 + k * 0.537, 8, false);
        g.box(2.529, -3.454, 1.185, 1.835, 0.084, 1.379, Walnut);
        g.box(2.529, -3.398, 1.237, 1.722, 0.038, 1.276, 0xb88d62);
        for (int j = 0; j < 3; ++j) {
            double x = 1.982 + 0.54 * j, z = 1.837 + (j % 2) * 0.117;
            g.art(j == 0 ? 39 : j == 1 ? 272 : 46, x, -3.372, z, 0.482, 0.667, 0);
            g.rod({x, -3.37, z + 0.292}, {x, -3.343, z + 0.292}, 0.021, j == 2 ? 0xda883c : Pine, Matte, 8,
                  -1.0, true);
        }
        files(g, 2.525, -3.003, 0.0, 1.818, false);
        timepiece(g, -2.212, -3.382, 2.867, time, false);
        planter(g, 1.973, -1.384, 0.0, 1.38);
        planter(g, -1.862, -0.986, 0.0, 0.982);
    }
    const double sign = blue ? 2.212 : 2.33;
    g.box(0, -3.265, sign - 0.03 - w * 0.126, w + 0.125, 0.109, w * 0.252 + 0.06, metal, Steel);
    g.box(0, -3.21, sign - w * 0.124, w + 0.044, 0.041, w * 0.248, blue ? Navy : Pine);
    legend(g, blue ? 0 : 1, 0, -3.184, sign, w, w * 0.241);
    waitingSeats(g, blue ? -1.0 : 1.0, blue);
    if (blue)
        waitingSeats(g, 1.0, true);
    else {
        // Low sideboard below the frosted windows.
        g.box(-3.308, 1.61, 0.044, 0.563, 2.374, 0.745, Walnut);
        g.box(-3.308, 1.61, 0.787, 0.632, 2.418, 0.045, Oak);
        for (int j = 0; j < 5; ++j) {
            double y = 0.67 + j * 0.467;
            g.box(-3.029, y, 0.092, 0.036, 0.456, 0.657, Oak);
            g.box(-3.005, y, 0.61, 0.022, 0.114, 0.022, Brass, Steel);
        }
        planter(g, -3.29, 0.835, 0.832, 0.662);
        g.box(-3.304, 1.973, 0.834, 0.374, 0.529, 0.239, Aluminium);
        g.box(-3.121, 1.973, 0.926, 0.051, 0.395, 0.068, Charcoal);
        g.box(-3.293, 1.973, 1.073, 0.369, 0.519, 0.035, Charcoal);
        g.box(-3.293, 1.973, 1.107, 0.369, 0.519, 0.035, White);
    }
}

void swivel(Geometry& g, double x, bool blue) {
    const auto hue = blue ? SteelBlue : Pine;
    const double y = -1.656;
    shadow(g, x, y, 0.0, 0.915, 0.908);
    for (int k = 0; k < 5; ++k) {
        double a = nl::tau * k / 5.0;
        FVector foot(x + 0.269 * std::sin(a), y + 0.269 * std::cos(a), 0.073);
        g.rod({x, y, 0.121}, foot, 0.018, Aluminium, Steel);
        g.rod(foot - FVector(0, 0, 0.062), foot, 0.035, Black, Matte, 9, -1.0, true);
    }
    g.rod({x, y, 0.09}, {x, y, 0.426}, 0.043, Charcoal, Steel, 8);
    g.box(x, y, 0.386, 0.499, 0.483, 0.077, hue);
    g.box(x, y - 0.22, 0.424, 0.478, 0.063, 0.665, Black);
    g.box(x, y - 0.191, 0.581, 0.46, 0.054, 0.491, hue);
    for (double s : {-1.0, 1.0}) {
        g.box(x + 0.262 * s, y - 0.06, 0.416, 0.029, 0.059, 0.228, Aluminium, Steel);
        g.box(x + 0.262 * s, y, 0.633, 0.046, 0.308, 0.035, Charcoal);
    }
}

void terminal(Geometry& g, double x) {
    g.box(x, -1.056, Top, 0.278, 0.199, 0.022, SteelBlue, Steel);
    g.box(x, -1.044, Top + 0.022, 0.072, 0.04, 0.234, Charcoal, Steel);
    g.box(x, -1.037, Top + 0.146, 0.521, 0.035, 0.312, Black);
    g.box(x, -1.012, Top + 0.168, 0.341, 0.026, 0.203, Charcoal);
    for (int j = 0; j < 9; ++j)
        g.box(x + 0.024 * (j - 4), -0.995, Top + 0.324, 0.012, 0.011, 0.023, Black);
    g.box(x, -1.056, Top + 0.164, 0.489, 0.007, 0.275, 0x7399ac, Panel);
    g.box(x, -1.267, Top, 0.379, 0.141, 0.019, Black);
    g.paper(261, x, -1.267, Top + 0.023, 0.36, 0.13, White, -nl::tau * 0.25);
    g.box(x + 0.247, -1.291, Top, 0.062, 0.091, 0.026, Charcoal);
    g.rod({x, -1.004, Top + 0.182}, {x + 0.054, -0.969, Top + 0.007}, 0.006, Black);
}

void counter(Geometry& g, bool blue) {
    const uint32 surface = blue ? 0xe3ebec : 0xc68f5c, apron = blue ? Blue : Walnut;
    const double w = blue ? 4.85 : 2.668, x = blue ? 1.204 : 0.0;
    shadow(g, x, DeskY, 0.003, w + 0.963, 1.971);
    g.box(x, DeskY, Top - 0.09, w, 0.795, 0.044, blue ? SteelBlue : Walnut);
    g.box(x, DeskY, Top - 0.047, w + 0.018, 0.798, 0.047, surface, Flooring);
    g.box(x, Front - 0.083, 0.108, w - 0.099, 0.078, 0.578, apron);
    for (double side : {-1.0, 1.0}) {
        const double q = x + side * (w * 0.5 - 0.158);
        g.box(q, DeskY, 0.012, 0.172, 0.694, Top - 0.1, apron);
        g.box(q, DeskY, 0.006, 0.216, 0.715, 0.076, blue ? SteelBlue : Walnut);
    }
    if (blue) {
        g.box(x, Front - 0.035, 0.185, w - 0.117, 0.049, 0.041, Aluminium, Steel);
        g.box(x, Front - 0.031, 0.578, w - 0.123, 0.047, 0.017, 0x9cdcff, Luminous);
        g.box(x, Front - 0.061, 0.034, w - 0.105, 0.077, 0.096, SteelBlue);
        g.box(1.185, DeskY, 0.013, 0.081, 0.682, 0.679, SteelBlue);
        // Glazed dividers at the sides leave a completely open sightline.
        for (double u : {-1.153, 1.185, 3.531}) {
            g.box(u, DeskY, Top, 0.045, 0.766, 0.961, 0x99cedf, Window);
            g.box(u, DeskY, Top, 0.025, 0.773, 0.057, Aluminium, Steel);
            g.box(u, DeskY, Top + 0.947, 0.023, 0.779, 0.017, Aluminium, Steel);
            g.box(u, DeskY, Top + 0.572, 0.048, 0.763, 0.046, Blue);
            for (double y : {-1.344, -0.6})
                g.box(u, y, Top, 0.032, 0.027, 0.96, Aluminium, Steel);
        }
        for (int i = 0; i < 2; ++i) {
            const double u = i ? 2.241 : 0.0;
            for (double side : {-1.0, 1.0})
                g.rod({u + 0.489 * side, -1.04, 2.963}, {u + 0.489 * side, -1.04, 3.34}, 0.013, Aluminium,
                      Steel);
            g.box(u, -1.04, 2.614, 1.417, 0.116, 0.379, Navy);
            legend(g, i + 2, u, -0.976, 2.799, 1.355, 0.327);
            g.box(u, -0.979, 2.619, 1.331, 0.014, 0.014, i ? 0xb0bdc6 : 0x58ecc9, Luminous);
        }
        terminal(g, -0.679);
        terminal(g, 2.253);
        binders(g, 2.816, -1.099, Top, 6, true);
        swivel(g, 2.251, true);
    } else {
        for (int j = -16; j <= 16; ++j)
            g.box(0.075 * j, Front - 0.041, 0.119, 0.052, 0.017, 0.537, 0x95613a);
        for (double h : {0.125, 0.628})
            g.box(0, Front - 0.025, h, 2.483, 0.023, 0.014, Brass, Steel);
        // Banker's lamp, with a pulled chain and a warm lower diffuser.
        g.rod({-0.98, -1.09, Top}, {-0.98, -1.09, Top + 0.035}, 0.13, Brass, Steel, 16, 0.104, true);
        g.rod({-0.98, -1.09, Top + 0.035}, {-0.98, -1.09, 1.174}, 0.021, Brass, Steel, 12);
        g.rod({-0.98, -1.09, 1.17}, {-0.98, -0.935, 1.267}, 0.015, Brass, Steel, 10);
        g.box(-0.98, -0.914, 1.187, 0.33, 0.164, 0.085, Pine);
        g.box(-0.98, -0.914, 1.269, 0.304, 0.13, 0.025, 0x417467);
        g.box(-0.98, -0.914, 1.172, 0.29, 0.14, 0.016, 0xffd786, Luminous);
        g.rod({-0.891, -0.915, 1.177}, {-0.891, -0.915, 1.074}, 0.002, Brass, Steel);
        g.rod({-0.891, -0.915, 1.072}, {-0.891, -0.915, 1.051}, 0.007, Brass, Steel);
    }
    swivel(g, 0.049, blue);
    // Files, mug and pen cup. Keep all tall objects outside the sightline
    // from the over-shoulder camera through the record to the staff member.
    for (int k = 0; k < 4; ++k) {
        const double a = 0.958 + 0.009 * k, b = -1.127 + 0.016 * (k % 3), h = Top + 0.036 * k;
        g.box(a, b, h, 0.297, 0.237, 0.03, Pearl);
        g.box(a, b, h + 0.03, 0.319, 0.249, 0.006, k % 2 ? 0xbd7849 : apron);
        g.box(a, b + 0.121, h, 0.314, 0.008, 0.035, k % 2 ? 0xbd7849 : apron);
        g.box(a, b + 0.129, h + 0.009, 0.135, 0.005, 0.017, Pearl);
    }
    g.paper(262, 0.979, -1.113, Top + 0.147, 0.274, 0.215, White, 0.071);
    const double cup = blue ? 0.504 : -0.51;
    g.rod({cup, -1.224, Top}, {cup, -1.224, Top + 0.129}, 0.04, blue ? Navy : Pine, Matte, 16, 0.055, true);
    g.rod({cup, -1.224, Top + 0.128}, {cup, -1.224, Top + 0.131}, 0.049, 0x6c4126, Matte, 16, -1.0, true);
    g.box(cup + 0.065, -1.224, Top + 0.033, 0.044, 0.019, 0.065, blue ? Navy : Pine);
    g.rod({-0.592, -0.743, Top}, {-0.592, -0.743, Top + 0.117}, 0.046, blue ? SteelBlue : Walnut, Matte, 14,
          -1.0, true);
    for (int i = -2; i <= 2; ++i)
        g.rod(
            {-0.592, -0.743, Top + 0.009},
            {-0.592 + 0.024 * i, -0.738 + 0.016 * std::cos(i * 6.73), Top + 0.213 + 0.014 * std::sin(i * 5.11)},
            0.0055, i % 2 ? 0xe3a244 : Blue, Matte, 6, -1.0, true);
    g.box(0.566, -0.906, Top, 0.419, 0.111, 0.012, blue ? Aluminium : Brass, Steel);
    g.box(0.566, -0.898, Top + 0.012, 0.413, 0.035, 0.106, blue ? Navy : Pine);
    legend(g, blue ? 4 : 5, 0.566, -0.878, Top + 0.064, 0.402, 0.1);
    g.box(0.056, -1.239, Top, 0.338, 0.226, 0.004, blue ? Blue : Pine);
    g.paper(262, 0.056, -1.239, Top + 0.006, 0.298, 0.199, White, -nl::tau * 0.25);
    // The signable page faces south. Leave the last row for the live pen.
    g.box(0.0, -0.813, Top, 0.316, 0.401, 0.012, blue ? Navy : 0x704331);
    g.box(0.0, -0.813, Top + 0.012, 0.291, 0.371, 0.005, Pearl);
    g.paper(blue ? 273 : 274, 0.0, -0.813, Sheet, 0.281, 0.366, White, nl::tau * 0.25);
    g.box(0.0, -0.99, Sheet, 0.103, 0.033, 0.009, Aluminium, Steel);
}

// Small bone-local fittings distinguish staff from students in the same
// rig. The cap, lapels and pass follow the head and breathing animation.
void wardrobe(FNLScene& scene, FNLRig& body, const TArray<UMaterialInstanceDynamic*>& paints, bool blue) {
    auto mount = [&](Geometry& g, const TCHAR* bone) {
        auto* item = mesh(scene, false);
        g.finish(item, paints, Site, Site.base);
        item->AttachToComponent(body.Bones.FindChecked(bone),
                                FAttachmentTransformRules::SnapToTargetIncludingScale);
    };
    Geometry coat(0);
    // Fit a collared shirt or cardigan over the stock student windbreaker.
    // The lanyard follows these same chest depths as the wearer leans in.
    const uint32 cloth = blue ? 0x5985ad : 0x87453b;

    struct Cut {
        double z, x, y;
    };

    const Cut cut[] = {{0.143, 0.171, 0.115}, {0.244, 0.183, 0.128}, {0.322, 0.188, 0.134},
                       {0.39, 0.196, 0.128},  {0.458, 0.209, 0.113}, {0.492, 0.199, 0.096},
                       {0.537, 0.095, 0.081}};
    auto tailor = [&](FVector p) {
        return blue ? p : FVector(p.X * 0.945, p.Y * 0.965, p.Z * 0.937);
    };
    auto shape = [&](Cut u, double angle) {
        auto roundCorner = [](double s) {
            return std::copysign(std::pow(std::abs(s), 0.81), s);
        };
        return tailor({u.x * roundCorner(std::sin(angle)), 0.006 - u.y * roundCorner(std::cos(angle)), u.z});
    };
    for (int j = 1; j < 7; ++j) {
        for (int k = 0; k < 24; ++k) {
            const double a = k * nl::tau / 24.0, b = (k + 1) * nl::tau / 24.0;
            coat.face(shape(cut[j - 1], a), shape(cut[j - 1], b), shape(cut[j], b), shape(cut[j], a), cloth);
        }
        if (j >= 4) {
            auto blouse = [&](Cut r, double s) {
                return tailor({s * (r.z - 0.32) * 0.338, -r.y - 0.003, r.z});
            };
            coat.face(blouse(cut[j - 1], -1.0), blouse(cut[j - 1], 1.0), blouse(cut[j], 1.0),
                      blouse(cut[j], -1.0), Pearl);
        }
    }
    for (double s : {-1.0, 1.0}) {
        Geometry sleeve(0);
        // Cover both trim bands on the original sleeve and taper the
        // shoulder into the arm instead of ending in an exposed cylinder.
        const Cut cuff[] = {{-0.159, 0.028, 0.055}, {-0.117, 0.021, 0.075}, {-0.083, 0.018, 0.081},
                            {-0.046, 0.013, 0.081}, {-0.013, 0.004, 0.074}, {0.023, -0.009, 0.049}};
        auto sleevePoint = [&](Cut r, int k) {
            const double a = k * nl::tau / 20.0;
            return tailor({s * r.x + r.y * 0.938 * std::sin(a), 0.005 - r.y * std::cos(a), r.z});
        };
        for (int i = 1; i < 6; ++i)
            for (int k = 0; k < 20; ++k)
                sleeve.face(sleevePoint(cuff[i - 1], k), sleevePoint(cuff[i - 1], k + 1),
                            sleevePoint(cuff[i], k + 1), sleevePoint(cuff[i], k), cloth);
        mount(sleeve, s > 0 ? TEXT("upperArmR") : TEXT("upperArmL"));
        const auto a = tailor({s * 0.042, -0.113, 0.456}), b = tailor({s * 0.076, -0.078, 0.544});
        const auto c = tailor({s * 0.118, -0.097, 0.481}), d = tailor({s * 0.09, -0.119, 0.419});
        if (s < 0)
            coat.face(a, b, c, d, blue ? Navy : 0xb5664a);
        else
            coat.face(d, c, b, a, blue ? Navy : 0xb5664a);
    }
    if (blue) {
        Geometry cap(0);
        const auto band = [&](double a, double b, double r, double top, uint32 c) {
            cap.rod({0, 0, a}, {0, 0, b}, r, c, Matte, 24, top, true);
        };
        band(0.151, 0.205, 0.12, 0.125, Navy);
        band(0.173, 0.182, 0.124, 0.125, Aluminium);
        band(0.205, 0.252, 0.125, 0.148, 0x244464);
        band(0.252, 0.277, 0.148, 0.126, Navy);
        band(0.277, 0.289, 0.126, 0.008, Navy);
        cap.rod({0, -0.108, 0.148}, {0, -0.108, 0.16}, 0.094, Black, Matte, 24, 0.096, true);
        cap.rod({0, -0.124, 0.223}, {0, -0.146, 0.223}, 0.025, Brass, Steel, 6, -1.0, true);
        cap.rod({0, -0.147, 0.223}, {0, -0.149, 0.223}, 0.013, Aluminium, Steel, 6, -1.0, true);
        mount(cap, TEXT("head"));
        for (double s : {-1.0, 1.0}) {
            coat.box(0.157 * s, 0.0, 0.495, 0.081, 0.118, 0.022, Navy);
            for (int k = 0; k < 2; ++k)
                coat.box(s * (0.163 + k * 0.016), 0, 0.516, 0.006, 0.097, 0.005, Aluminium, Steel);
            coat.box(s * 0.087, -0.117, 0.257, 0.102, 0.027, 0.085, 0x527fa6);
            coat.box(s * 0.087, -0.133, 0.325, 0.106, 0.013, 0.021, 0x34608a);
            coat.box(s * 0.081, -0.126, 0.359, 0.084, 0.012, 0.026, Navy);
            for (int k = -2; k <= 2; ++k)
                coat.box(s * 0.081 + 0.012 * k, -0.134, 0.368, 0.006, 0.005, 0.009, White);
        }
        coat.rod({0, -0.14, 0.265}, {0, -0.136, 0.399}, 0.029, Navy, Matte, 4, 0.023, true);
        coat.rod({0, -0.136, 0.399}, {0, -0.11, 0.49}, 0.023, Navy, Matte, 4, 0.017, true);
        coat.rod({0, -0.11, 0.489}, {0, -0.094, 0.537}, 0.017, Navy, Matte, 4, 0.027, true);
    } else {
        for (double s : {-1.0, 1.0}) {
            coat.rod({s * 0.066, -0.084, 0.503}, {s * 0.038, -0.126, 0.409}, 0.006, 0xe3ad63);
            coat.rod({s * 0.038, -0.126, 0.409}, {0, -0.138, 0.328}, 0.006, 0xe3ad63);
        }
        coat.box(0, -0.134, 0.224, 0.082, 0.013, 0.112, Pine);
        coat.box(0, -0.142, 0.233, 0.071, 0.006, 0.077, Pearl);
        coat.box(-0.014, -0.146, 0.264, 0.03, 0.003, 0.036, 0x6896ae);
        coat.box(0, -0.146, 0.245, 0.052, 0.003, 0.008, Pine);
        coat.box(0, -0.144, 0.323, 0.022, 0.007, 0.02, Brass, Steel);
    }
    mount(coat, TEXT("torso"));
}

void lights(FNLMeetingScene& set, FNLScene& scene, bool blue) {
    const FLinearColor white = blue ? FLinearColor(0.843f, 0.929f, 1.0f) : FLinearColor(1.0f, 0.843f, 0.637f);
    int n = 0;
    auto place = [&](double x, double y, double z, float intensity, float radius, FLinearColor color) {
        if (set.Lamps.Num() == n)
            set.Lamps.Add(scene.Host->GetWorld()->SpawnActor<APointLight>());
        auto* host = set.Lamps[n++];
        auto* lamp = CastChecked<UPointLightComponent>(host->GetLightComponent());
        lamp->SetMobility(EComponentMobility::Movable);
        lamp->SetCastShadows(false);
        lamp->SetSourceRadius(radius * 0.076f);
        lamp->SetSoftSourceRadius(radius * 0.106f);
        lamp->SetAttenuationRadius(radius);
        lamp->SetLightColor(color);
        host->SetActorLocation(world(x, y, z));
        lamp->SetIntensity(intensity);
    };
    place(1.48, 0.134, 2.434, 486.0f, 541.0f, white);
    place(-1.808, -0.312, 2.575, 362.0f, 498.0f, FLinearColor(0.752f, 0.889f, 1.0f));
    place(0.05, -2.097, 2.861, 235.0f, 427.0f, white);
    place(0.0, 2.818, 2.718, 498.0f, 587.0f, white);
    place(-0.982, -0.921, 1.115, blue ? 0.0f : 21.0f, 117.0f, FLinearColor(1.0f, 0.674f, 0.35f));
}

FVector nib(double t) {
    // An abstract flourish with two loops and an underline. The pen and
    // the deposited ink use the same samples, including on slow frames.
    if (t > 0.79)
        return FVector(0.082 - 0.354 * (t - 0.79), -0.675 + 0.041 * (t - 0.79), Sheet + 0.002);
    const double u = t / 0.79;
    return FVector(-0.014 + u * 0.096 + 0.008 * std::sin(4.0 * nl::tau * u),
                   -0.675 - 0.009 * std::sin(5.0 * nl::tau * u) - 0.006 * std::sin(3.0 * nl::tau * u),
                   Sheet + 0.002);
}

void writingTools(FNLMeetingScene& set, FNLScene& scene, const TArray<UMaterialInstanceDynamic*>& paints) {
    set.Footing = mesh(scene, false);
    set.Pen = mesh(scene, false);
    set.Ink = mesh(scene, false);
    Geometry pen(0), feet(0);
    shadow(feet, 0.0, 0.02, 0.002, 0.831, 0.719);
    feet.finish(set.Footing, paints, Site, Site.base);
    const FVector end(0.122, 0.016, 0.132);
    pen.rod(FVector::ZeroVector, end * 0.15, 0.001, Aluminium, Steel, 8, 0.007, true);
    pen.rod(end * 0.15, end, 0.007, 0x164472, Matte, 10, -1.0, true);
    pen.rod(end * 0.64, end * 0.9, 0.0074, 0xebb44c, Matte, 10, -1.0, true);
    for (double s : {0.24, 0.62, 0.93})
        pen.rod(end * s, end * (s + 0.035), 0.0078, Aluminium, Steel, 9);
    pen.finish(set.Pen, paints, Site, Site.base);
}

void positions(FNLMeetingScene& set, const nl::Conduct& record, double now,
               const TArray<UMaterialInstanceDynamic*>& paints) {
    const bool approaching = record.stage == nl::Conduct::Stage::Approach;
    const bool signing = record.stage == nl::Conduct::Stage::Signed;
    constexpr int samples = 64;
    const int step = signing ? int(samples * nl::ease(record.elapsed / 0.305)) : 0;
    const double stroke = double(step) / samples;
    const double end = signing ? nl::ease((record.elapsed - 0.306) / 0.537) : 0.0;
    // Cut to a consistent mark at the desk regardless of the side used to
    // approach it. The player's saved location outside the room never moves.
    const nl::V at = approaching ? record.local : nl::V{-0.165, -0.326};
    auto& visitor = set.Visitor[set.Gender];
    visitor.Pose({Site.world(at), Site.base + 0.008, approaching ? record.yaw : 0.0});
    visitor.Walk(approaching ? record.gait : 0.0, approaching ? record.speed : 0.0, now);
    set.Footing->SetRelativeLocation(world(at.x, at.z, 0.0));
    set.Pen->SetVisibility(!approaching);
    if (step != set.InkStep) {
        if (step) {
            Geometry ink(0);
            for (int i = 0; i < step; ++i) {
                const FVector a = nib(double(i) / samples), b = nib(double(i + 1) / samples);
                const FVector edge = FVector(a.Y - b.Y, b.X - a.X, 0).GetSafeNormal() * 0.0016;
                ink.face(a - edge, b - edge, b + edge, a + edge, Navy);
            }
            ink.finish(set.Ink, paints, Site, Site.base);
        } else
            set.Ink->SetVisibility(false);
        set.InkStep = step;
    }
    if (!approaching) {
        const double down = signing ? 1.0 - end : nl::ease(record.elapsed / 0.445) * 0.66;
        visitor.Bone(TEXT("torso"), -0.167 - 0.203 * down, -0.03, 0.015);
        visitor.Bone(TEXT("head"), -0.087 - 0.31 * down + 0.018 * std::sin(2.2 * now), 0.021, 0.107);
        const auto tip = nib(stroke) + FVector(0.038 * end, 0.015 * end, (signing ? 0.048 * end : 0.031));
        const FVector hand = tip + FVector(0.037, 0.019, 0.067);
        visitor.Reach(1, FVector(at.z - hand.Y, hand.X - at.x, hand.Z - 0.008) * 100.0,
                      FVector(-0.67, 1, -0.45));
        visitor.Bone(TEXT("upperArmL"), 0.13 + 0.203 * down, 0.063);
        visitor.Bone(TEXT("foreArmL"), 0.19 + 0.035 * std::sin(now * 1.8));
        set.Pen->SetRelativeLocation(world(tip.X, tip.Y, tip.Z));
    }
    auto& staff = set.Staff[set.Shown];
    const nl::V seat{0.049, -1.656};
    FNLSchoolScene::Sit(staff, {Site.world(seat), Site.base, nl::halfTurn}, now, false);
    const double glance = nl::clamp(nl::turn((at - seat).yaw() - nl::halfTurn), -0.717, 0.717);
    const double listen = signing ? 0.61 * (1.0 - end) : 0.0;
    const double gesture =
        approaching ? 0.0 : nl::ease(record.elapsed / 0.45) * (1.0 - nl::ease((record.elapsed - 0.53) / 0.72));
    staff.Bone(TEXT("torso"), -0.112 - 0.054 * listen, 0.0, 0.21 * glance);
    staff.Bone(TEXT("head"), 0.223 - 0.459 * listen + 0.029 * std::sin(2.8 * now), -0.016, 0.79 * glance);
    staff.Reach(1, FVector(45.7, 13.1, 100.0 * (Top + 0.061 - (0.552 - (set.Shown ? 0.916 : 0.858)))),
                FVector(-0.23, 0.96, -0.52));
    staff.Reach(-1,
                FVector(44.1 + 7.0 * gesture, -16.4 + 4.0 * gesture,
                        100.0 * (Top + 0.06 - (0.552 - (set.Shown ? 0.916 : 0.858))) + 10.2 * gesture),
                FVector(-0.21, -0.93, -0.62));
}
}
}

void FNLMeetingScene::Draw(ANingliuMode& game, bool visible) {
    using namespace meeting;
    const auto& record = game.Record;
    const int choice = visible && record.inside() ? int(record.police) : -1;
    const int gender = game.Person.Gender == 1 ? 1 : 0;
    if (choice < 0 && Shown < 0)
        return;
    if (choice != Shown || gender != Gender) {
        if (Shown >= 0) {
            Staff[Shown].Show(false);
            Visitor[Gender].Show(false);
        }
        Shown = choice;
        Gender = gender;
        InkStep = -1;
        if (choice < 0) {
            for (auto* piece : {Room, Footing, Pen, Ink})
                piece->SetVisibility(false);
            for (auto* light : Lamps)
                light->GetLightComponent()->SetIntensity(0.0f);
            return;
        }
        auto& scene = game.Scene;
        const auto& paints = game.Lessons.Paints;
        if (!Room) {
            Room = teaching::mesh(scene);
            writingTools(*this, scene, paints);
        }
        if (RoomKind != choice || ClockMinute != int(game.CurrentTime())) {
            teaching::Geometry furniture(choice);
            shell(furniture, record.police, scene.Solar > 0.36);
            backdrop(furniture, record.police, game.CurrentTime());
            counter(furniture, record.police);
            furniture.finish(Room, paints, Site, Site.base);
            RoomKind = choice;
            ClockMinute = int(game.CurrentTime());
        }
        Room->SetVisibility(true);
        Footing->SetVisibility(true);
        lights(*this, scene, record.police);
        auto& member = Staff[choice];
        if (!member.Root) {
            member = scene.Rig(choice ? TEXT("male") : TEXT("female"));
            wardrobe(scene, member, paints, record.police);
        }
        member.Show(true);
        scene.Outfit(member, 0, 0, choice ? 0 : 1, 5, !choice);
        member.Color(TEXT("jacket"), scene.Color(choice ? 0x598dbb : 0x974e3f));
        member.Color(TEXT("shoes"), scene.Color(Black));
        auto& student = Visitor[gender];
        if (!student.Root)
            student = scene.Rig(gender ? TEXT("female") : TEXT("male"));
        student.Show(true);
        const auto& p = game.Person;
        scene.Outfit(student, p.Jacket, p.Pants, p.Hair, p.Bag, p.Glasses);
    }
    positions(*this, record, game.Seconds, game.Lessons.Paints);
}

void FNLMeetingScene::Camera(ANingliuMode& game, double /*Dt*/) {
    using namespace meeting;
    const auto& r = game.Record;
    if (!r.inside())
        return;
    if (r.stage == nl::Conduct::Stage::Approach) {
        const auto p = r.local;
        game.Scene.View(world(0.73 + p.x * 0.667, p.z + 2.87, 2.131 + p.z * 0.049),
                        world(0.05 + p.x * 0.39, p.z * 0.45 - 0.968, 1.006), 68.0);
    } else {
        // Over the writing shoulder. The pen and the staff member stay above
        // the dialogue panel, even as the camera eases in for the signature.
        const bool signedPage = r.stage == nl::Conduct::Stage::Signed;
        const double push = signedPage ? 1.0 : nl::ease(r.elapsed / 0.534);
        const double read = signedPage ? nl::ease(r.elapsed / 0.614) : 0.0;
        const double margin = game.Person.Gender ? 0.0 : 0.126;
        game.Scene.View(world(1.818 + margin - 0.08 * push + 0.041 * read,
                              1.321 + margin - 0.112 * push - 0.062 * read, 1.708 + 0.132 * read),
                        world(0.024, -0.962, 1.086 + margin * 0.26 - 0.024 * read),
                        57.5 - 1.32 * push - 0.25 * read);
    }
}
