// Camera-space hands and weapons. The front post sits below the actual ray.
static void Glove(Mesh& m, Pt grip, bool left) {
    const double sign = left ? -1 : 1;
    const Pt wrist = grip + Pt(-.115, sign * .05, -.045);
    const Pt elbow = grip + Pt(-.34, sign * .18, -.231);
    m.finish = Mesh::Enamel;
    m.rod(elbow, wrist, .075, Blue, 10, .051);
    m.rod(elbow + (wrist - elbow) * .66, elbow + (wrist - elbow) * .78, .062, Snow, 10, .058);
    m.rod(elbow + (wrist - elbow) * .87, wrist, .06, Ink, 10, .053);
    m.rod(wrist, grip, .045, Edge, 10, .055);
    m.ball(grip + Y * (sign * .018), Pt(.063, .043, .057), Ink);
    for (int j = 0; j < 4; ++j) {
        const Pt knuckle = grip + Pt(.031 - .006 * j, sign * .012, .028 - .022 * j);
        m.rod(knuckle + Y * (sign * .036), knuckle - Y * (sign * .054), .014, 0x384755, 8, .011);
        m.ball(knuckle + Y * (sign * .027), {.019, .019, .016}, Edge, 7, 4);
    }
    m.rod(grip + Pt(-.041, sign * .038, .013), grip + Pt(.017, sign * .052, .058), .018, Edge);
    m.block(wrist + Pt(.015, sign * .042, .021), {.049, .016, .027}, Orange, {0, 0, -sign * 22});
}

static void Handheld(Mesh& m, nl::Gear gear) {
    const bool pistol = gear == nl::Gear::Pistol, rocket = gear == nl::Gear::Launcher;
    const double sight = pistol ? .542 : rocket ? .704 : .747;
    if (rocket) {
        m.finish = Mesh::Metal;
        m.rod({.115, 0, 0}, {.817, 0, 0}, .083, Edge, 16);
        m.rod({.272, 0, 0}, {.571, 0, 0}, .091, 0x557665, 18);
        for (int i = 0; i < 8; ++i)
            m.rod({.31 + i * .03, 0, 0}, {.321 + i * .03, 0, 0}, .093, 0x445846, 16);
        for (double x : {.199, .263, .573, .733, .796})
            m.rod({x, 0, 0}, {x + .026, 0, 0}, .097, x == .573 ? Orange : Ink, 16);
        m.finish = Mesh::Enamel;
        m.rod({.802, 0, 0}, {.954, 0, 0}, .055, 0x547659, 16, .118);
        m.rod({.954, 0, 0}, {1.144, 0, 0}, .118, 0x758b65, 16, .026);
        m.rod({.921, 0, 0}, {.957, 0, 0}, .118, Orange, 16);
        m.rod({1.142, 0, 0}, {1.177, 0, 0}, .027, Edge, 12, .007);
        m.block({.376, -.088, .034}, {.15, .046, .12}, Ink);
        m.rod({.28, -.092, .078}, {.496, -.092, .078}, .046, Edge, 12);
        m.rod({.272, -.092, .078}, {.312, -.092, .078}, .049, Ink, 12);
        m.finish = Mesh::Glass;
        m.rod({.27, -.092, .078}, {.274, -.092, .078}, .034, 0x387876, 14);
        m.finish = Mesh::Enamel;
        m.block({.488, 0, -.126}, {.07, .041, .162}, Ink);
        Glove(m, {.476, 0, -.159}, false);
        Glove(m, {.633, -.03, -.103}, true);
    } else {
        const double grip = pistol ? .368 : .302;
        const uint32 jacket = pistol ? 0xc0c8c6 : 0x587980;
        m.block({grip, 0, -.083}, {.076, .057, .16}, Ink, {-13, 0, 0});
        m.block({grip + .041, 0, -.038}, {.109, .041, .061}, Edge);
        if (!pistol) {
            m.skin(Mesh::section(.114, -.021, .041, .059), Mesh::section(.31, 0, .041, .071), Ink, Edge, true);
            m.block({.451, 0, -.106}, {.078, .056, .184}, Ink, {12, 0, 0});
            m.block({.46, 0, -.154}, {.079, .059, .021}, Orange, {12, 0, 0});
            m.skin(Mesh::section(.474, .005, .044, .044), Mesh::section(.748, .005, .039, .039), Ink, jacket,
                   true);
            for (int k = 0; k < 8; ++k) {
                const double x = .504 + .029 * k;
                m.block({x, -.043, .009}, {.017, .009, .052}, Edge);
                m.block({x, 0, .049}, {.017, .062, .014}, Edge);
            }
            m.finish = Mesh::Metal;
            m.rod({.67, 0, .001}, {.9, 0, .001}, .021, Ink, 12);
            m.rod({.839, 0, .001}, {.916, 0, .001}, .028, Edge, 12);
            m.rod({.863, 0, .001}, {.881, 0, .001}, .029, Orange, 12);
            m.finish = Mesh::Enamel;
            m.block({.372, 0, .079}, {.126, .074, .042}, Ink);
            for (double sign : {-1., 1.})
                m.block({.38, .031 * sign, .127}, {.074, .012, .068}, Edge);
            m.block({.38, 0, .164}, {.075, .067, .014}, Ink);
            m.finish = Mesh::Lamp;
            m.block({.34, 0, .124}, {.003, .0016, .0016}, Red);
            m.finish = Mesh::Enamel;
            Glove(m, {.616, -.031, -.047}, true);
        }
        m.skin(Mesh::section(grip - .049, 0, .035, .047), Mesh::section(pistol ? .579 : .506, 0, .035, .047),
               jacket, jacket, true);
        for (int k = 0; k < 6; ++k)
            m.block({grip - .039 + .013 * k, -.035, .007}, {.006, .006, .041}, Edge, {-12, 0, 0});
        m.block({grip + .084, 0, .051}, {.104, .055, .008}, Ink);
        m.block({grip + .044, -.039, -.013}, {.035, .009, .014}, Orange);
        if (pistol) {
            m.rod({.569, 0, 0}, {.613, 0, 0}, .026, Edge, 12);
            for (double sign : {-1., 1.}) {
                m.block({.354, sign * .02, .057}, {.023, .016, .023}, Ink);
                m.finish = Mesh::Lamp;
                m.block({.341, sign * .02, .059}, {.006, .007, .007}, Pool);
                m.finish = Mesh::Enamel;
            }
        }
        Glove(m, {grip - .008, .008, -.085}, false);
    }
    m.finish = Mesh::Metal;
    m.block({sight, 0, rocket ? .123 : .068}, {.019, .011, rocket ? .084 : .036}, Ink);
    m.finish = Mesh::Lamp;
    m.block({sight - .011, 0, rocket ? .159 : .079}, {.008, .009, .01}, Orange);
}
