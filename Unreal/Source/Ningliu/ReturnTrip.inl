// Included inside namespace nl. A throw has two phases: while holding, the
// rider braces on the street side. Releasing sends the same bike to an
// already validated landing. Saving before impact always saves the pickup.
struct FenceToss {
    int id = -1;
    bool released = false;
    Pose start{}, ready{}, feet{}, end{};
    V across{};
    double held = 0.0, elapsed = 0.0;
    static constexpr double needed = 0.85, raise = 0.19, flight = 1.48, settle = 0.31;

    bool active() const { return id >= 0; }

    double power() const { return clamp(held / needed, 0.0, 1.0); }

    double time() const { return clamp((elapsed - raise) / flight, 0.0, 1.0); }

    double launch() const { return ease(elapsed / raise); }

    double dip() const { return ease(held / 0.52) * (1.0 - launch()); }

    Pose midair(double t) const {
        // Parabolic clearance is shared by the prediction, collision samples
        // and rendered chassis. The two wheels turn around the local axle.
        const double t0 = clamp(t, 0.0, 1.0);
        const double h = mix(ready.h + 1.08, end.h, t0) + 0.5 * 9.81 * flight * flight * t0 * (1.0 - t0);
        const auto from = ready.p + across * 0.17;
        return {from + (end.p - from) * t0, h, ready.ang};
    }

    Pose visual(double& pitch, double& roll) const {
        const double t = time();
        pitch = 0.18 * std::sin(t * tau);
        roll = -0.14 * std::sin(t * halfTurn);
        if (t > 0.0) {
            Pose q = midair(t);
            const double s = clamp((elapsed - raise - flight) / settle, 0.0, 1.0);
            q.h += 0.093 * std::sin(halfTurn * s) * (1.0 - s);
            return q;
        }
        const double a = ease(held / 0.43), up = launch();
        return {start.p + (ready.p - start.p) * a + across * (up * 0.17),
                mix(start.h, ready.h, a) + 0.27 * power() + up * 0.81,
                turn(start.ang + turn(ready.ang - start.ang) * a)};
    }
};
