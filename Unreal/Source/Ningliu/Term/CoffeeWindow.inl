namespace libraryMesh {
// First ground-floor bay of the library's southeast tower. The shallow
// counter stays in the existing stone reveal. The canopy clears head height.
void coffeeWindow(Geometry& g) {
    constexpr double x = 21.77 - (11.88 - 0.85) / 3.0;
    constexpr double y = 16.61 + 12.59 / 2.0;
    constexpr uint32 cobalt = 0x154fb8, dark = 0x102c59, milk = 0xfff4dc, bean = 0xa96232;
    g.box(x, y + 0.127, 0.01, 2.17, 0.104, 2.44, dark);
    g.box(x, y + 0.192, 0.95, 1.994, 0.031, 1.43, 0x17252d);
    g.box(x, y + 0.204, 0.04, 2.09, 0.086, 0.887, cobalt);
    for (int i = -13; i <= 13; ++i)
        g.box(x + i * 0.076, y + 0.255, 0.08, 0.041, 0.018, 0.815, 0x2866c0);
    for (int s : {-1, 1})
        g.box(x + s * 1.029, y + 0.254, 0.045, 0.09, 0.112, 2.412, dark, Steel);
    g.box(x, y + 0.237, 0.903, 2.267, 0.312, 0.075, 0xd7a16b);
    g.box(x, y + 0.395, 0.938, 2.242, 0.017, 0.031, milk);
    // Two countertop dispensers and a little menu between the shelves.
    for (int s : {-1, 1}) {
        double a = x + s * 0.637;
        g.box(a, y + 0.238, 1.398, 0.491, 0.099, 0.038, bean);
        g.box(a, y + 0.238, 1.902, 0.491, 0.099, 0.038, bean);
        for (int i = -1; i <= 1; ++i) {
            const double b = a + i * 0.144;
            const auto color = i == 0 ? milk : 0xc88348;
            g.box(b, y + 0.238, 1.44, 0.108, 0.039, 0.185, color);
            g.box(b, y + 0.263, 1.49, 0.068, 0.02, 0.061, i == 0 ? cobalt : milk);
            g.rod({b, y + 0.253, 1.941}, {b, y + 0.253, 2.096}, 0.053, milk, Matte, 8, 0.059, true);
            g.rod({b, y + 0.253, 2.096}, {b, y + 0.253, 2.122}, 0.061, bean, Matte, 8, 0.061, true);
        }
    }
    g.box(x, y + 0.225, 1.447, 0.697, 0.032, 0.762, 0x365263);
    for (int i = 0; i < 6; ++i) {
        const double a = 2.1 - i * 0.111;
        g.box(x - 0.082, y + 0.251, a, 0.425 - (i % 3) * 0.041, 0.009, i ? 0.017 : 0.041, i ? milk : 0xffbb65);
        g.box(x + 0.231, y + 0.251, a, 0.091, 0.009, 0.023, milk);
    }
    for (int i = 0; i < 3; ++i) {
        double a = x - 0.048 + i * 0.184;
        g.rod({a, y + 0.319, 0.978}, {a, y + 0.319, 1.169}, 0.047, i == 2 ? cobalt : milk, Matte, 12, 0.066,
              true);
        g.rod({a, y + 0.319, 1.048}, {a, y + 0.319, 1.119}, 0.056, i == 2 ? milk : cobalt, Matte, 12, 0.064);
        g.rod({a, y + 0.319, 1.169}, {a, y + 0.319, 1.189}, 0.07, dark, Matte, 12, 0.066, true);
    }
    g.box(x - 0.602, y + 0.287, 0.978, 0.285, 0.142, 0.312, 0xc68a50);
    g.box(x - 0.602, y + 0.363, 1.045, 0.168, 0.011, 0.111, milk);
    for (int s : {-1, 1})
        g.box(x - 0.602 + s * 0.068, y + 0.289, 1.284, 0.012, 0.024, 0.102, bean);
    g.box(x - 0.602, y + 0.289, 1.377, 0.146, 0.024, 0.014, bean);

    g.box(x, y + 0.496, 2.397, 2.68, 0.992, 0.107, dark);
    g.box(x, y + 0.836, 2.376, 2.383, 0.054, 0.021, 0xffce8e, Luminous);
    g.box(x, y + 0.939, 2.411, 2.682, 0.202, 0.554, cobalt);
    g.box(x, y + 1.045, 2.413, 2.681, 0.012, 0.028, 0x92caf7, Luminous);

    // Raised letters and the cup icon are part of the portal mesh, including
    // when the HUD is hidden for photo mode.
    auto stripe = [&](double a, double h, double w, double d) {
        g.box(x + a, y + 1.054, 2.7 + h - d * 0.5, w, 0.024, d, milk, Luminous);
    };
    stripe(-0.989, -0.041, 0.255, 0.165);
    stripe(-0.989, -0.162, 0.338, 0.024);
    stripe(-0.831, -0.034, 0.088, 0.107);
    for (int i = -1; i <= 1; ++i)
        stripe(-0.992 + i * 0.074, 0.12, 0.023, i == 0 ? 0.126 : 0.081);
    for (int i = 0; i < 6; ++i) {
        double a = -0.57 + i * 0.331;
        if (i < 2) {
            const double cut = i == 0 ? 0.669 : 0.0;
            auto point = [&](int k) {
                double angle = cut + (nl::tau - 2.0 * cut) * k / 20;
                return FVector(x + a + 0.113 * std::cos(angle), y + 1.063, 2.7 + 0.14 * std::sin(angle));
            };
            for (int j = 0; j < 20; ++j)
                g.rod(point(j), point(j + 1), 0.025, milk, Luminous, 6);
        } else {
            stripe(a - 0.082, 0.0, 0.052, 0.322);
            stripe(a, 0.137, 0.203, 0.048);
            stripe(a - 0.011, 0.012, 0.182, 0.046);
            if (i >= 4)
                stripe(a, -0.137, 0.203, 0.048);
        }
    }
}
} // namespace libraryMesh
