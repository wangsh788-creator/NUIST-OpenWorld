#include "NingliuScene.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Actor.h"

// All strips share one translucent draw. Geometry is local to the swimmer,
// in centimetres, and follows the breaststroke phase rather than the frame rate.
void FNLScene::Wake(const nl::Pose& At, double Speed, double Step, double Time, bool Wet) {
    if (!Wet) {
        if (Ripple && Ripple->IsVisible())
            Ripple->SetVisibility(false);
        return;
    }
    const double m = nl::ease((Speed - 0.12) / 1.83);
    const double phase = std::fmod(Step / nl::tau + 2.0, 1.0);
    const double brightness = 0.29 + 0.71 * Solar;
    const double pulse = 0.52 + 0.48 * std::sin((phase - 0.16) * nl::tau);
    const bool make = !Ripple;
    if (make) {
        Ripple = NewObject<UProceduralMeshComponent>(Host);
        Ripple->SetupAttachment(Host->GetRootComponent());
        Ripple->SetCastShadow(false);
        Ripple->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Ripple->SetGenerateOverlapEvents(false);
        Ripple->SetCanEverAffectNavigation(false);
        Ripple->SetTranslucentSortPriority(6);
        Ripple->SetMaterial(0, Material(TEXT("ripple")));
    }
    if (!Ripple->IsVisible())
        Ripple->SetVisibility(true);
    Ripple->SetWorldLocationAndRotation(World(At.p, -0.394), FRotator(0, FMath::RadiansToDegrees(At.ang), 0));
    TArray<FVector> points;
    TArray<FColor> colors;
    TArray<int32> faces;
    points.Reserve(1152);
    colors.Reserve(1152);
    auto vertex = [&](double x, double y, double z, double strength) {
        points.Emplace(x, y, z);
        colors.Emplace(132, 219, 244, static_cast<uint8>(255 * nl::clamp(brightness * strength, 0.0, 0.82)));
    };
    // Two fading edges on each crest keep the white foam from looking solid.
    auto strip = [&](int i, double x, double y, double dx, double dy, double a) {
        int n = points.Num();
        vertex(x - dx, y - dy, 0.0, 0.0);
        vertex(x, y, 0.07, a);
        vertex(x + dx, y + dy, 0.0, 0.0);
        if (make && i > 0)
            faces.Append({n - 3, n - 2, n, n, n - 2, n + 1, n - 2, n - 1, n + 1, n + 1, n - 1, n + 2});
    };
    auto ring = [&](double x, double y, double age, double extent, double sx, double alpha) {
        constexpr int N = 48;
        const double r = 10.0 + extent * age;
        for (int i = 0; i <= N; i++) {
            const double angle = nl::tau * i / N;
            const double u = std::cos(angle), v = std::sin(angle);
            const double width = 1.7 + 2.1 * age + 1.1 * m;
            const double radius = r + (1.2 + 1.2 * m) * std::sin(5 * angle + Time * 3.0) +
                                  1.15 * std::cos(9 * angle - 2.3 * Time) +
                                  0.7 * std::sin(13 * angle + age * 6.0);
            const double breakup =
                0.61 + 0.23 * std::sin(7 * angle - 3.91 * Time) + 0.16 * std::cos(16 * angle + Time * 2.81);
            strip(i, x + u * sx * radius, y + v * radius, width * u * sx, width * v,
                  alpha * breakup * (1.0 - age));
        }
    };
    const double wave = Time * 0.71;
    for (double offset : {0.0, 0.49}) {
        double age = std::fmod(wave + offset, 1.0);
        ring(14.0 - m * age * 80.0, 0, age, 104.0 + m * 26.0, 1.0 + m * 0.17, 0.51 + 0.17 * m);
    }
    for (double side : {-1.0, 1.0}) {
        const double age = std::fmod(Time * 0.834 + 0.16, 1.0);
        ring(23.0 + m * 53.0 - m * 28.0 * age, side * (38.0 + m * 25.0), age, 51.0, 1.03,
             0.45 + 0.28 * m * pulse);
        // Bow waves move away from the shoulders, then broaden aft.
        for (int i = 0; i <= 41; i++) {
            double u = i / 41.0;
            double x = 69.0 - u * 272.0;
            const double wobble =
                2.3 * std::sin(u * 28.0 + Time * 5.0 + side) + 1.53 * std::sin(u * 47.0 - Time * 3.7);
            double y = side * (22.0 + 77.0 * u + 0.8 * wobble);
            double strength =
                m * nl::ease(u * 6.8) * (1.0 - nl::ease((u - 0.35) / 0.65)) *
                (0.51 + 0.18 * std::sin(u * 76 + Time * 4.1) + 0.08 * std::cos(u * 37.0 - Time * 4.8));
            strip(i, x, y, 1.23, side * (3.7 + u * 2.8), strength);
        }
        // Tiny beads appear by the hands while pulling and by the heels on kick.
        for (int j = 0; j < 23; j++) {
            const double life = std::fmod(Time * 1.58 + 0.618 * j + (side > 0 ? 0.128 : 0.0), 1.0);
            const bool foot = j >= 12;
            const double x = (foot ? -68.0 : 64.0) + 19.0 * std::cos(4.6 * j) - life * (20.0 + m * 33.0);
            const double y = side * ((foot ? 17.0 : 43.0) + 17.0 * std::sin(1.34 * j) + life * 18.0);
            const double r = 0.9 + 0.82 * std::sin(nl::tau * life + 0.69 * j);
            const double h =
                4.0 * life * (1.0 - life) * m * (foot ? 2.7 : 5.4) * (0.65 + 0.27 * std::sin(2.3 * j));
            const double a =
                (1.0 - life) * (0.13 + m * 0.68) * (foot ? 1.0 - 0.49 * pulse : 0.43 + 0.57 * pulse);
            const int n = points.Num();
            vertex(x - r, y, h, a);
            vertex(x, y + r, h, a * 0.5);
            vertex(x + r, y, h + 0.63, a);
            vertex(x, y - r, h + 0.63, a * 0.5);
            if (make)
                faces.Append({n, n + 1, n + 2, n, n + 2, n + 3});
        }
    }
    const TArray<FVector2D> uv;
    const TArray<FProcMeshTangent> tangent;
    const TArray<FVector> normals;
    if (make) {
        Ripple->CreateMeshSection(0, points, faces, normals, uv, colors, tangent, false);
        Ripple->RegisterComponent();
    } else
        Ripple->UpdateMeshSection(0, points, normals, uv, colors, tangent);
}
