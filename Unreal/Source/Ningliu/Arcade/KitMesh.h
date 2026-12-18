#pragma once
#include "NingliuScene.h"
#include "GameFramework/Actor.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

// Local X is the nose. Model dimensions are metres, like the collision rig.
// Bake each independently moving assembly once. Only trails use a fresh buffer.
namespace kitart {
using Pt = FVector;
inline const Pt X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
constexpr uint32 Ink = 0x162332, Edge = 0x364755, Iron = 0x687988, Rubber = 0x161e27, Orange = 0xff973d,
                 Snow = 0xe2e9de, Blue = 0x236989, Pool = 0x67eeda, Pine = 0x305a5e, Cyan = 0x62c1b5,
                 Red = 0xff5134;

struct Mesh {
    enum Finish {
        Enamel,
        Metal,
        Glass,
        Lamp,
        Mist,
        Count
    };
    FProcMeshSection Part[Count];
    Finish finish = Enamel;
    float alpha = 1;
    FQuat align = FQuat::Identity;
    Pt offset = Pt::ZeroVector;

    void frame(Pt p = Pt::ZeroVector, FQuat rotation = FQuat::Identity) {
        offset = p;
        align = rotation;
    }

    void tri(Pt a, Pt b, Pt c, Pt out, uint32 colour, double mul = 1) {
        Pt n = ((b - a) ^ (c - a)).GetSafeNormal(1e-16);
        if (n.IsNearlyZero())
            return;
        if ((n | out) < 0.0) {
            Swap(b, c);
            n = -n;
        }
        FProcMeshVertex v;
        v.Normal = align.RotateVector(n);
        v.Tangent = FProcMeshTangent(align.RotateVector((b - a).GetSafeNormal()), false);
        v.Color = (FNLScene::Color(colour) * float(mul)).ToFColor(false);
        v.Color.A = uint8(FMath::Clamp(alpha, 0.f, 1.f) * 255);
        auto& part = Part[finish];
        const uint32 start = uint32(part.ProcVertexBuffer.Num());
        for (const Pt& p : {a, b, c}) {
            v.Position = (offset + align.RotateVector(p)) * 100;
            part.SectionLocalBox += v.Position;
            part.ProcVertexBuffer.Add(v);
        }
        part.ProcIndexBuffer.Append({start, start + 2, start + 1});
    }

    void face(Pt a, Pt b, Pt c, Pt d, Pt n, uint32 colour, double mul = 1) {
        tri(a, b, c, n, colour, mul);
        tri(c, d, a, n, colour, mul);
    }

    void block(Pt p, Pt size, uint32 colour, FRotator rot = FRotator::ZeroRotator) {
        const FQuat q(rot);
        Pt axis[3] = {q.RotateVector(X) * (.5 * size.X), q.RotateVector(Y) * (.5 * size.Y),
                      q.RotateVector(Z) * (.5 * size.Z)};
        for (int j = 0; j < 3; ++j) {
            const Pt u = axis[(j + 1) % 3], v = axis[(j + 2) % 3];
            for (double sign : {-1., 1.}) {
                const Pt w = axis[j] * sign;
                face(p + w - u - v, p + w + u - v, p + w + u + v, p + w - u + v, w, colour,
                     j == 2 && sign < 0 ? .69 : 1.);
            }
        }
    }

    void rod(Pt a, Pt b, double radius, uint32 colour, int count = 10, double tip = -1.0) {
        const Pt n = (b - a).GetSafeNormal();
        if (n.IsNearlyZero())
            return;
        const Pt u = (n ^ (FMath::Abs(n.Z) > .98 ? Y : Z)).GetSafeNormal(), v = n ^ u;
        if (tip < 0)
            tip = radius;
        Pt last = u;
        for (int j = 1; j <= count; ++j) {
            const double angle = nl::tau * j / count;
            const Pt next = u * std::cos(angle) + v * std::sin(angle);
            const Pt p = a + last * radius, q = a + next * radius, r = b + next * tip, s = b + last * tip;
            face(p, q, r, s, last + next, colour);
            tri(p, q, a, -n, colour, .91);
            tri(s, r, b, n, colour);
            last = next;
        }
    }

    // An octagonal section with cropped corners. Blend successive sections
    // into a faceted hull without relying on a particular triangulation.
    struct Ring {
        Pt p[8];
    };
    static Ring section(double x, double z, double w, double h, double cut = .33) {
        const double b = w * (1 - cut), k = h * (1 - cut);
        return {{{x, -b, z - h},
                 {x, b, z - h},
                 {x, w, z - k},
                 {x, w, z + k},
                 {x, b, z + h},
                 {x, -b, z + h},
                 {x, -w, z + k},
                 {x, -w, z - k}}};
    }
    void skin(const Ring& a, const Ring& b, uint32 paint, uint32 upper = 0, bool cap = false) {
        const Pt ca = (a.p[0] + a.p[4]) * .5, cb = (b.p[0] + b.p[4]) * .5;
        const Pt dir = cb - ca;
        for (int j = 0; j < 8; ++j) {
            const int k = (j + 1) % 8;
            face(a.p[j], a.p[k], b.p[k], b.p[j], a.p[j] + a.p[k] - ca * 2,
                 upper && (j >= 3 && j <= 5) ? upper : paint,
                 j == 0             ? .72
                 : j == 3 || j == 5 ? 1.09
                                    : 1.);
            if (cap) {
                tri(a.p[j], a.p[k], ca, -dir, paint);
                tri(b.p[j], b.p[k], cb, dir, paint);
            }
        }
    }

    void ball(Pt p, Pt scale, uint32 colour, int sides = 9, int rows = 6) {
        auto pt = [&](int i, int j) {
            const double a = i * nl::tau / sides, t = (double(j) / rows - .5) * nl::halfTurn;
            return p + Pt(std::cos(a) * std::cos(t) * scale.X, std::sin(a) * std::cos(t) * scale.Y,
                          std::sin(t) * scale.Z);
        };
        for (int j = 0; j < rows; ++j)
            for (int i = 0; i < sides; ++i) {
                const Pt a = pt(i, j), b = pt(i + 1, j), c = pt(i + 1, j + 1), d = pt(i, j + 1);
                face(a, b, c, d, (a + b + c + d) * .25 - p, colour);
            }
    }

    // Tail numbers and side skirts use the same little enamel stencil.
    void unitNumber(Pt p, double sign, double size, uint32 colour) {
        for (int mask : {0x5b, 0x06, 0x6f}) {
            const double x[] = {0, .5, .5, 0, -.5, -.5, 0}, z[] = {1, .5, -.5, -1, -.5, .5, 0};
            for (int i = 0; i < 7; ++i) {
                if (!(mask & (1 << i)))
                    continue;
                const bool bar = i == 0 || i == 3 || i == 6;
                block(p + Pt(sign * x[i], 0, z[i]) * size, Pt(bar ? 1.04 : .19, .073, bar ? .185 : .937) * size,
                      colour);
            }
            p.X += sign * size * 1.55;
        }
    }

    void commit(FNLScene& scene, UProceduralMeshComponent*& component, bool shadow = true) {
        if (!component) {
            component = NewObject<UProceduralMeshComponent>(scene.Host);
            component->SetupAttachment(scene.Host->GetRootComponent());
            component->SetMobility(EComponentMobility::Movable);
            component->SetCanEverAffectNavigation(false);
            component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            component->SetGenerateOverlapEvents(false);
            component->SetMaterial(0, scene.Material(TEXT("solid")));
            component->SetMaterial(1, scene.Material(TEXT("metal")));
            component->SetMaterial(2, scene.Material(TEXT("window")));
            auto* light = scene.Material(TEXT("kitglow"), true);
            light->SetScalarParameterValue(TEXT("Emit"), 3.7f);
            component->SetMaterial(3, light);
            component->SetMaterial(4, scene.Material(TEXT("ripple")));
        }
        component->SetCastShadow(shadow);
        for (int i = 0; i < Count; ++i) {
            auto& section = Part[i];
            if (section.ProcIndexBuffer.IsEmpty()) {
                if (component->GetProcMeshSection(i))
                    component->ClearMeshSection(i);
                continue;
            }
            section.bEnableCollision = false;
            component->SetProcMeshSection(i, section);
        }
        if (!component->IsRegistered())
            component->RegisterComponent();
    }
};
} // namespace kitart
