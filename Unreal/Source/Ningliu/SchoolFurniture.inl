// Seminar suites have one boardroom table. Meeting seats face their partners
// across a central cable trench rather than all facing the blackboard.
void seminarTable(Geometry& g, const nl::TeachingPlan& plan, const nl::StudyDesk& d, int id) {
    const auto& t = g.theme;
    const double x = d.middle.x, y = d.middle.z, w = d.width;
    shadow(g, x, y, 0.0, w + 2.6, 3.86);
    // Inlaid wood top, a dark central strip and a pair of recessed power bays.
    g.box(x, y, 0.689, w, 1.46, 0.058, 0x885939);
    g.box(x, y, 0.744, w - 0.02, 1.431, 0.027, 0xb77d50);
    g.box(x, y, 0.772, w - 0.469, 0.141, 0.015, 0x443c30, Steel);
    const int count = d.places / 2;
    for (int i = 0; i < count; ++i) {
        const double cx = x + w * ((i + 0.5) / count - 0.5);
        if (i % 2 == 1)
            for (double dx : {-0.08, 0.08}) {
                g.box(cx + dx, y, 0.787, 0.14, 0.078, 0.009, 0x9c9991, Steel);
                g.box(cx + dx, y, 0.796, 0.059, 0.034, 0.007, 0x272a2d);
            }
        if (i)
            g.box(cx - w * 0.5 / count, y, 0.77, 0.008, 1.423, 0.003, 0x96633f);
    }
    for (double dx : {-0.401, 0.0, 0.401}) {
        g.box(x + w * dx, y, 0.044, 0.201, 0.704, 0.658, 0x75543f);
        g.box(x + w * dx, y, 0.006, 0.284, 0.87, 0.05, Charcoal, Steel);
    }
    if (plan.oufang() && nl::oufang::topic(plan.level, plan.rooms[d.room].id) == nl::oufang::modelling)
        oufangMesh::surface(g, x, y, 0.791, 0.146);
    for (const auto& seat : plan.chairs) {
        if (seat.desk != id)
            continue;
        const int k = std::abs(seat.slot) - 1;
        const double s = seat.slot > 0 ? 1.0 : -1.0, u = seat.p.x, v = seat.p.z;
        shadow(g, u, v, 0.002, 0.839, 0.937);
        g.rod({u, v, 0.096}, {u, v, 0.427}, 0.042, Charcoal, Steel, 8);
        for (int n = 0; n < 5; ++n) {
            const double a = nl::tau * n / 5.0;
            const FVector end(u + 0.232 * std::sin(a), v + 0.232 * std::cos(a), 0.073);
            g.rod({u, v, 0.116}, end, 0.017, Aluminium, Steel, 6);
            g.rod(end - FVector(0, 0, 0.061), end, 0.035, Charcoal, Matte, 6, -1, true);
        }
        g.box(u, v, 0.399, 0.477, 0.445, 0.082, t.chair);
        g.box(u, v + s * 0.213, 0.452, 0.417, 0.053, 0.467, Charcoal);
        g.box(u, v + s * 0.228, 0.699, 0.49, 0.076, 0.301, t.chair);
        g.box(u, v + s * 0.268, 0.771, 0.355, 0.015, 0.058, SteelBlue);
        for (double edge : {-0.26, 0.26}) {
            g.box(u + edge, v, 0.403, 0.033, 0.055, 0.238, Aluminium, Steel);
            g.box(u + edge, v, 0.632, 0.049, 0.315, 0.031, Charcoal);
        }
        const double lap = y + s * 0.331;
        if ((k + (s > 0 ? 1 : 0)) % 3 == 1) {
            g.box(u, lap, 0.777, 0.415, 0.294, 0.021, 0x67717a, Steel);
            g.paper(261, u, lap + 0.033 * s, 0.799, 0.318, 0.175, White,
                    s > 0 ? nl::tau * 0.25 : -nl::tau * 0.25);
            g.box(u, lap - s * 0.14, 0.792, 0.415, 0.015, 0.259, 0x263439, Steel);
            if (plan.changwang())
                g.art(changwangMesh::uv(11), u, lap - s * 0.126, 0.927, 0.382, 0.219, s > 0 ? 0 : 2,
                      ChangwangScreen);
            else if (plan.oufang())
                g.art(oufangMesh::uv(9), u, lap - s * 0.126, 0.927, 0.382, 0.219, s > 0 ? 0 : 2, OufangScreen);
            else
                g.art((k % 2 == 0 ? 8 : 9), u, lap - s * 0.126, 0.927, 0.382, 0.219, s > 0 ? 0 : 2, Panel);
            g.box(u, lap - s * 0.151, 0.901, 0.057, 0.005, 0.047, 0xbdc8cb, Steel);
        } else {
            g.paper(k % 2 ? 263 : 262, u, lap + 0.126 * s, 0.779, 0.251, 0.31, White,
                    s * nl::tau * 0.25 + 0.091 * std::cos(k));
            g.rod({u + 0.18, lap, 0.794}, {u + 0.198, lap + 0.184 * s, 0.794}, 0.006, 0x1c4366);
        }
        if (k % 2 == 0) {
            double q = u - s * 0.292;
            g.rod({q, lap, 0.775}, {q, lap, 0.912}, 0.036, 0xb2cdca, Matte, 9, 0.042, true);
            g.rod({q, lap, 0.912}, {q, lap, 0.917}, 0.033, 0x65412a, Matte, 9, 0.033, true);
            g.box(q + 0.052, lap, 0.809, 0.055, 0.021, 0.07, 0x96b9bd);
        }
    }
}

void studyLamp(Geometry& g, double x, double y, double z, double width, int i) {
    // Low reading divider and a double-shade desk lamp with warm diffusers.
    g.box(x - 0.271, y, z + 0.759, 0.042, width - 0.011, 0.305, 0x41695f);
    g.box(x - 0.271, y, z + 1.054, 0.051, width, 0.034, 0xb19358, Steel);
    const double side = i % 2 == 0 ? 1.0 : -1.0, u = x - 0.164, v = y + side * width * 0.374;
    g.rod({u, v, z + 0.765}, {u, v, z + 0.796}, 0.096, 0x80714d, Steel, 9, -1, true);
    g.rod({u, v, z + 0.793}, {u, v, z + 1.187}, 0.019, 0xb89d6a, Steel, 7);
    g.rod({u, v, z + 1.18}, {u, v - side * 0.132, z + 1.213}, 0.017, 0xb89d6a, Steel, 7);
    g.box(u, v - 0.132 * side, z + 1.176, 0.19, 0.369, 0.081, 0x29584d);
    g.box(u, v - 0.132 * side, z + 1.159, 0.145, 0.304, 0.017, 0xffe5a1, Luminous);
    g.box(u, v - 0.132 * side, z + 1.251, 0.114, 0.301, 0.021, 0x457362);
}

void readingShelf(Geometry& g, const nl::StudyRoom& r, double x, double mid, double w, int side) {
    // Alternating books pull forward out of the backing map, so spines and
    // shadows remain visible when walking along the shelves.
    for (int row = 0; row < 3; ++row) {
        for (int part = -1; part <= 1; ++part) {
            const double left = mid + (part - 0.5) * w / 3.0 + 0.071;
            for (int k = 0; k < 7; ++k) {
                const int seed = r.id * 11 + row * 35 + k * 11 + part * 8;
                const double py = left + (k + 0.58) * (w / 3.0 - 0.15) / 7.0;
                const double h = 0.19 + (seed % 6) * 0.018;
                const double z = 0.209 + row * 0.658;
                const uint32 covers[] = {0x274050, 0x456052, 0x8f5439, 0xac914f, 0x9c6749, 0x305573};
                if (seed % 4 == 3)
                    continue;
                for (int p = 0; p < 2; ++p) {
                    double top = z + (p == 1 ? 0.313 : 0.0), u = x + side * (0.253 + 0.011 * (seed % 4));
                    g.box(u, py, top, 0.108, 0.078, h, covers[(seed + p) % 6]);
                    g.box(u + side * 0.055, py, top + 0.041, 0.011, 0.065, 0.04, 0xe4d8b6);
                    g.box(u + side * 0.055, py, top + h * 0.749, 0.015, 0.05, 0.011, 0xe9daa6);
                }
            }
        }
    }
}

void labBench(Geometry& g, const nl::TeachingPlan& p, const nl::StudyRoom& r) {
    const auto& t = g.theme;
    const double y = r.center(), x = r.b - 0.333, w = r.depth() * 0.658;
    g.box(x, y, 0.081, 0.472, w, 0.811, 0x61737a);
    g.box(x, y, 0.009, 0.423, w * 0.94, 0.081, Charcoal);
    g.box(x, y, 0.89, 0.519, w + 0.046, 0.062, 0xc3cabf);
    const int count = int(std::round(w / 0.598));
    for (int j = 0; j < count; j++) {
        const double u = y + w * ((j + 0.5) / count - 0.5);
        g.box(x - 0.243, u, 0.152, 0.027, w / count - 0.019, 0.694, t.trim);
        g.box(x - 0.275, u, 0.712, 0.044, 0.159, 0.027, Charcoal, Steel);
    }
    if (p.changwang()) {
        changwangMesh::racks(g, r);
        return;
    }
    if (p.oufang()) {
        oufangMesh::lab(g, x, y, w, nl::oufang::optical(p.level, r.id));
        return;
    }
    if (r.kind == nl::RoomUse::Computer) {
        // Patch cabinets, switch stack and status lights.
        for (double s : {-1.0, 1.0}) {
            const double u = y + 0.241 * s * w;
            g.box(x, u, 0.951, 0.44, 0.649, 1.406, 0x293b43);
            for (int j = 0; j < 9; ++j) {
                double h = 0.999 + j * 0.144;
                g.box(x - 0.229, u, h, 0.05, 0.589, 0.12, 0x475361);
                g.art(264, x - 0.26, u, h + 0.059, 0.475, 0.113, 3, Letter, 0x3c4752);
                g.box(x - 0.262, u - 0.242, h + 0.037, 0.009, 0.028, 0.042, (j % 4 == 1 ? 0xf3af59 : 0x4fdea6),
                      Luminous);
            }
            for (double k : {-0.299, 0.299})
                g.box(x - 0.255, u + k, 0.991, 0.062, 0.034, 1.334, Charcoal, Steel);
        }
        g.art(68 + 169, r.b - 0.107, y, 1.733, 0.854, 0.219, 3);
        return;
    }
    // Meteorological demonstration bench: a louvred instrument shelter,
    // funnel gauge, display module and laminated weather chart.
    const double q = y + w * 0.285;
    for (double a : {-0.183, 0.183})
        for (double c : {-0.242, 0.242})
            g.box(x + a, q + c, 0.953, 0.036, 0.036, 0.736, 0xeee8da);
    g.box(x, q, 1.208, 0.419, 0.524, 0.039, 0xcbd5d9);
    g.box(x, q, 1.665, 0.506, 0.611, 0.056, 0xf1eedf);
    g.box(x, q, 1.717, 0.452, 0.554, 0.036, 0xc7d9e1);
    for (int k = 0; k < 8; ++k) {
        double u = 1.263 + k * 0.051;
        g.box(x, q, u, 0.449, 0.541, 0.026, k % 2 ? 0xd3dfe2 : 0xe6e5df);
    }
    double gauge = y - 0.286 * w;
    g.rod({x, gauge, 0.952}, {x, gauge, 1.407}, 0.102, Aluminium, Steel, 16);
    g.rod({x, gauge, 1.407}, {x, gauge, 1.529}, 0.095, 0xbacbce, Steel, 16, 0.181, true);
    g.rod({x, gauge, 1.529}, {x, gauge, 1.538}, 0.162, 0x445b6a, Matte, 16, -1, true);
    g.box(x, y, 0.953, 0.23, 0.41, 0.238, 0xe9e4d4);
    g.art(8, x - 0.117, y, 1.076, 0.301, 0.163, 3, Panel);
    g.box(r.b - 0.119, y, 1.64, 0.076, 1.087, 1.086, SteelBlue);
    g.art(266 + (p.level % 2), r.b - 0.161, y, 2.182, 1.038, 1.042, 3, Letter);
}
