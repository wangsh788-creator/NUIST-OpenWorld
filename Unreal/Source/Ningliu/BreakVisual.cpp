#include "BreakVisual.h"
#include "BreakCut.h"
#include "NingliuMode.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace NLBreak {
using Kind = nl::ImpactKind;
using Site = nl::BreakSite;
using Corner = nl::fracture::Corner;

struct FFrame {
    FVector Origin, Right, Into;
    nl::fracture::Aperture Box;
    FBox Bounds;
    bool Elevated = false;

    explicit FFrame(const Site& s)
        : Origin(FNLScene::World(s.point, s.base)), Right(FNLScene::World(s.across(), 0.0) * 0.01),
          Into(FNLScene::World(s.normal, 0.0) * -0.01),
          Box{{-0.5 * s.width - 0.022, 0.018, -0.74},
              {0.5 * s.width + 0.022, s.height + 0.025, s.depth + 0.09}},
          Bounds(ForceInit), Elevated(s.raised) {
        if (Elevated)
            Box.lo[1] = -.018;
        // Awnings, signs and roof edges extend beyond solid footprints.
        if (s.form == Site::Collapse) {
            Box.lo[0] -= 2.6;
            Box.hi[0] += 2.6;
            Box.lo[2] -= 3.4;
            Box.hi[2] += 3.4;
        }
        for (double x : {Box.lo[0], Box.hi[0]})
            for (double y : {Box.lo[1], Box.hi[1]})
                for (double z : {Box.lo[2], Box.hi[2]})
                    Bounds += Map(x, y, z);
    }

    FVector Map(double x, double y, double z) const {
        return Origin + (Right * x + FVector::UpVector * y + Into * z) * 100.0;
    }

    Corner Local(const FVector& p, double u = 0.0, double v = 0.0) const {
        const auto d = (p - Origin) * 0.01;
        return {d.Dot(Right), d.Z, d.Dot(Into), u, v};
    }
};

struct FRecord {
    UProceduralMeshComponent* Mesh = nullptr;
    int32 Section = 0;
    bool bWindow = false;
    TUniquePtr<FProcMeshSection> Pristine;

    FProcMeshSection* Get() const { return Mesh->GetProcMeshSection(Section); }

    void Restore() {
        if (!Pristine)
            return;
        Pristine->bSectionVisible = Get()->bSectionVisible;
        Mesh->SetProcMeshSection(Section, *Pristine);
        Pristine.Reset();
    }
};

struct FStem {
    UInstancedStaticMeshComponent* Mesh = nullptr;
    int32 Index = 0;
    FTransform Original;

    void Set(const FTransform& New) const { Mesh->UpdateInstanceTransform(Index, New, false, true, true); }
};

// Sample the actual triangles at the three cut edges. This separates blue
// glass, mullions, render and the dark core even on a layered facade.
struct FRim {
    static constexpr int Cells = 32;

    struct FPatch {
        double front = 1.0e4, back = -1.0e4;
        FColor light = FColor::White, dark = FColor::White;
        bool nearGlass = false, farGlass = false;
    };

    FPatch Tips[3][Cells];
    double PaneFloor = 1.0e4, PaneHead = -1.0e4;

    void Sample(const FFrame& f, const Corner& a, const Corner& b, const Corner& c, bool glass, FColor color) {
        const auto& box = f.Box;
        const double x1 = b.x - a.x, x2 = c.x - a.x, y1 = b.y - a.y, y2 = c.y - a.y;
        const double det = x1 * y2 - x2 * y1;
        if (FMath::Abs(det) < 0.000003)
            return;
        const double maxX = FMath::Max3(a.x, b.x, c.x), minX = FMath::Min3(a.x, b.x, c.x);
        const double maxY = FMath::Max3(a.y, b.y, c.y), minY = FMath::Min3(a.y, b.y, c.y);
        if (glass) {
            PaneFloor = FMath::Min(PaneFloor, FMath::Max(box.lo[1], minY));
            PaneHead = FMath::Max(PaneHead, FMath::Min(box.hi[1], maxY));
        }
        for (int k = 0; k < 3; ++k) {
            const bool top = k == 2;
            const double e = top ? box.hi[1] : (k ? box.hi[0] : box.lo[0]);
            if (e < (top ? minY : minX) || e > (top ? maxY : maxX))
                continue;
            const double start = box.lo[top ? 0 : 1], length = box.hi[top ? 0 : 1] - start;
            for (int i = 0; i < Cells; ++i) {
                const double r = start + length * (i + 0.5) / Cells;
                const double x = (top ? r : e) - a.x, y = (top ? e : r) - a.y;
                const double u = (x * y2 - y * x2) / det, v = (x1 * y - y1 * x) / det;
                if (u < -0.0001 || v < -0.0001 || u + v > 1.0001)
                    continue;
                const double z = a.z + u * (b.z - a.z) + v * (c.z - a.z);
                if (z < box.lo[2] || z > box.hi[2])
                    continue;
                auto& p = Tips[k][i];
                if (z < p.front) {
                    p.front = z;
                    p.light = color;
                    p.nearGlass = glass;
                }
                if (z > p.back) {
                    p.back = z;
                    p.dark = color;
                    p.farGlass = glass;
                }
            }
        }
    }
};

struct FFallingShell;
struct FCut {
    TUniquePtr<FFallingShell> Shell;
    FRim Rim;
    Site Key;
    double Time = 0.0, Surface = 0.0, GlassArea = 0.0;
    float Tilt = 0;
    int32 Changes = 0;
    TArray<FStem> Stems;
    UProceduralMeshComponent* Ruins = nullptr;
};

static FVector Unit(FVector v, const FVector& fallback) {
    return v.Normalize() ? v : fallback;
}

static FProcMeshVertex Blend(const FProcMeshVertex& a, const FProcMeshVertex& b, const FProcMeshVertex& c,
                             const Corner& p) {
    const double x = 1.0 - p.u - p.v, y = p.u, z = p.v;
    auto mix = [&](const auto& i, const auto& j, const auto& k) {
        return i * x + j * y + k * z;
    };
    FProcMeshVertex v;
    v.Position = mix(a.Position, b.Position, c.Position);
    v.Normal = Unit(mix(a.Normal, b.Normal, c.Normal), a.Normal);
    v.Tangent = FProcMeshTangent(
        Unit(mix(a.Tangent.TangentX, b.Tangent.TangentX, c.Tangent.TangentX), a.Tangent.TangentX),
        a.Tangent.bFlipTangentY);
    v.UV0 = mix(a.UV0, b.UV0, c.UV0);
    auto byte = [&](uint8 i, uint8 j, uint8 k) {
        return uint8(FMath::Clamp(FMath::RoundToInt(mix(i, j, k)), 0, 255));
    };
    v.Color = FColor(byte(a.Color.R, b.Color.R, c.Color.R), byte(a.Color.G, b.Color.G, c.Color.G),
                     byte(a.Color.B, b.Color.B, c.Color.B), byte(a.Color.A, b.Color.A, c.Color.A));
    return v;
}

#include "Arcade/Falling.inl"

// Probe and apply use the identical cut, including triangles whose vertices
// all lie outside the opening. Copy a batch only after the first positive hit.
static bool Slice(FRecord& r, const FFrame& f, FCut* change) {
    const auto* in = !change && r.Pristine ? r.Pristine.Get() : r.Get();
    if (!in || !in->SectionLocalBox.Intersect(f.Bounds))
        return false;
    const auto& idx = in->ProcIndexBuffer;
    const auto& vs = in->ProcVertexBuffer;
    FProcMeshSection out;
    bool touched = false;
    auto begin = [&](int32 prefix) {
        if (touched)
            return;
        touched = true;
        out.SectionLocalBox = in->SectionLocalBox;
        out.bEnableCollision = false;
        out.bSectionVisible = in->bSectionVisible;
        out.ProcVertexBuffer = vs;
        out.ProcIndexBuffer.Reserve(idx.Num() + 96);
        out.ProcIndexBuffer.Append(idx.GetData(), prefix);
    };
    const FVector low = f.Bounds.Min, high = f.Bounds.Max;
    for (int32 k = 0; k + 2 < idx.Num(); k += 3) {
        const auto &a = vs[idx[k]], &b = vs[idx[k + 1]], &c = vs[idx[k + 2]];
        auto miss = [](double p, double q, double z, double l, double h) {
            return (p < l && q < l && z < l) || (p > h && q > h && z > h);
        };
        auto test = [&]() {
            if (miss(a.Position.Z, b.Position.Z, c.Position.Z, low.Z, high.Z) ||
                miss(a.Position.X, b.Position.X, c.Position.X, low.X, high.X) ||
                miss(a.Position.Y, b.Position.Y, c.Position.Y, low.Y, high.Y))
                return false;
            const auto i = f.Local(a.Position), j = f.Local(b.Position, 1, 0), l = f.Local(c.Position, 0, 1);
            // Horizontal ground and threshold surfaces can span entire blocks.
            if (!f.Elevated && FMath::Max3(i.y, j.y, l.y) < 0.23 &&
                FMath::Max3(i.y, j.y, l.y) - FMath::Min3(i.y, j.y, l.y) < 0.03)
                return false;
            auto emit = [&](const Corner& p, const Corner& q, const Corner& t) {
                if (!change)
                    return;
                begin(k);
                auto append = [&](const Corner& vertex, uint32 id) {
                    out.ProcIndexBuffer.Add(
                        id != MAX_uint32 ? id : uint32(out.ProcVertexBuffer.Add(Blend(a, b, c, vertex))));
                };
                auto add = [&](const Corner& vertex) {
                    append(vertex, vertex.u == 0.0 && vertex.v == 0.0   ? idx[k]
                                   : vertex.u == 1.0 && vertex.v == 0.0 ? idx[k + 1]
                                   : vertex.u == 0.0 && vertex.v == 1.0 ? idx[k + 2]
                                                                        : MAX_uint32);
                };
                add(p);
                add(q);
                add(t);
            };
            double area = 0.0;
            nl::fracture::Polygon removed;
            if (!f.Box.cut(i, j, l, emit, area, change && change->Shell ? &removed : nullptr))
                return false;
            if (!change)
                return area > 0.00002;
            begin(k);
            if (change->Shell)
                change->Shell->Add(r, removed, f, a, b, c);
            else
                change->Rim.Sample(f, i, j, l, r.bWindow, a.Color);
            change->Surface += area;
            if (r.bWindow)
                change->GlassArea += area;
            return true;
        };
        if (test()) {
            if (!change)
                return true;
        } else if (touched)
            out.ProcIndexBuffer.Append(idx.GetData() + k, 3);
    }
    if (!touched)
        return false;
    if (!r.Pristine)
        r.Pristine = MakeUnique<FProcMeshSection>(*in);
    r.Mesh->SetProcMeshSection(r.Section, out);
    ++change->Changes;
    return true;
}

static void Tree(FNLScene& scene, FCut& e) {
    const auto origin = FNLScene::World(e.Key.point, 0.0);
    for (const auto* list : {&scene.NearTrees, &scene.FarTrees})
        for (auto* c : *list) {
            for (int32 i = 0, n = c->GetInstanceCount(); i < n; ++i) {
                FTransform tr;
                if (c->GetInstanceTransform(i, tr, false) &&
                    FVector::DistSquared2D(tr.GetLocation(), origin) < 3.24) {
                    e.Stems.Add({c, i, tr});
                    break;
                }
            }
        }
    e.Changes = e.Stems.Num();
}

static void Topple(FCut& e) {
    constexpr double span = 0.80; // Matches the second transient in BreakAudio.
    const double u = e.Time / span, t = FMath::Min(1.0, u);
    // A short initial kick gives way to gravity. The crown compresses and
    // springs back once before the trunk settles on the ground.
    const double kick = FMath::Clamp(e.Key.speed * 0.025, 0.14, 0.78);
    const double degrees = 85.8 * (kick * t + (1.0 - kick) * t * t) +
                           (u > 1.0 ? 4.75 * FMath::Sin((u - 1.0) * 19.0) * FMath::Exp(-6.0 * (u - 1.0)) : 0.0);
    e.Tilt = float(degrees);
    const auto direction = FNLScene::World(e.Key.normal, 0.0) * -0.01;
    const FQuat q(FVector::CrossProduct(FVector::UpVector, direction), FMath::DegreesToRadians(degrees));
    for (const auto& stem : e.Stems) {
        auto tr = stem.Original;
        tr.SetRotation(q * tr.GetRotation());
        tr.AddToTranslation(FVector(0, 0, 44.0 * e.Key.width * t));
        stem.Set(tr);
    }
}

static bool Rail(FNLScene& scene, const FFrame& f, FCut* e) {
    bool found = false;
    for (int32 group = 0; group < scene.Rails.Num(); ++group) {
        auto* c = scene.Rails[group];
        if (!c)
            continue;
        for (int32 i = 0, n = c->GetInstanceCount(); i < n; ++i) {
            FTransform tr;
            if (!c->GetInstanceTransform(i, tr, false))
                continue;
            const auto p = f.Local(tr.GetLocation());
            if (FMath::Abs(p.z - 0.156) > 0.26 || FMath::Abs(p.x) > 6.0)
                continue;
            auto scale = tr.GetScale3D();
            if (scale.Y < 0.0002)
                continue;
            const bool span = group < 3;
            const double half = span ? 1.50 * scale.Y : 0.165;
            const double start = p.x - half, end = p.x + half;
            if (start >= f.Box.hi[0] || end <= f.Box.lo[0])
                continue;
            if (!e)
                return true;
            found = true;
            FStem stem{c, i, tr};
            // Panels are shorter than the 4.2 m gap, so at most one
            // remainder can exist on each side. Keep its outer end fixed.
            const bool left = start < f.Box.lo[0];
            const double rest = left ? f.Box.lo[0] - start : end - f.Box.hi[0];
            if (span && rest > 0.05) {
                tr.AddToTranslation(f.Right * 100.0 * ((left ? start + 0.5 * rest : end - 0.5 * rest) - p.x));
                scale.Y = rest / 3.0;
            } else
                scale = FVector(0.00001);
            tr.SetScale3D(scale);
            stem.Set(tr);
            e->Stems.Add(stem);
        }
    }
    if (e)
        e->Changes = e->Stems.Num();
    return found;
}

#include "BreakRubble.inl"
} // namespace NLBreak

struct FNLBreakCache {
    FNLScene* Scene = nullptr;
    TArray<NLBreak::FRecord> Sources;
    TArray<NLBreak::FCut> Done;
    UProceduralMeshComponent* Spray = nullptr;
    int32 Flying = 0;
};

void FNLBreakView::Bind(ANingliuMode& game) {
    if (!Cache) {
        Cache = MakeShared<FNLBreakCache>();
        Cache->Scene = &game.Scene;
        for (const auto& part : game.Scene.FractureSources) {
            for (int32 k = 0; k < part.Component->GetNumSections(); ++k) {
                auto& r = Cache->Sources.AddDefaulted_GetRef();
                r.Mesh = part.Component;
                r.Section = k;
                r.bWindow = part.Surface == TEXT("window") || part.Surface == TEXT("landmarkglass") ||
                            part.Surface == TEXT("glass") || part.Surface == TEXT("skylight");
            }
        }
    }
    game.Damage.allowWall = [this](const auto& s) {
        return Possible(s);
    };
    game.Damage.allowFence = game.bSandbox;
    game.City.damage = &game.Damage;
}

bool FNLBreakView::Possible(const nl::BreakSite& s) const {
    if (!Cache)
        return false;
    if (s.kind == NLBreak::Kind::Tree)
        return true;
    const NLBreak::FFrame f(s);
    if (s.kind == NLBreak::Kind::Fence)
        return NLBreak::Rail(*Cache->Scene, f, nullptr);
    for (auto& r : Cache->Sources)
        if (NLBreak::Slice(r, f, nullptr))
            return true;
    return false;
}

void FNLBreakView::Clear(ANingliuMode& game) {
    if (!Cache)
        return;
    for (auto& r : Cache->Sources)
        r.Restore();
    for (int32 j = Cache->Done.Num() - 1; j >= 0; --j) {
        auto& e = Cache->Done[j];
        for (const auto& stem : e.Stems)
            stem.Set(stem.Original);
        if (e.Shell)
            e.Shell->Clear();
        if (e.Ruins)
            e.Ruins->DestroyComponent();
    }
    Cache->Done.Reset();
    if (Cache->Spray)
        Cache->Spray->SetVisibility(false);
    Cache->Flying = 0;
}

void FNLBreakView::Sync(ANingliuMode& game, double dt, bool instant) {
    if (!Cache)
        return;
    auto& world = game.Scene;
    const auto& changes = game.Damage.sites;
    auto& done = Cache->Done;
    if (done.Num() > int(changes.size()))
        Clear(game);
    for (int j = done.Num(); j < int(changes.size()); ++j) {
        auto& e = done.AddDefaulted_GetRef();
        e.Key = changes[j];
        const auto& s = e.Key;
        const NLBreak::FFrame f(s);
        if (!instant && s.form == nl::BreakSite::Collapse)
            e.Shell = MakeUnique<NLBreak::FFallingShell>();
        if (s.kind == NLBreak::Kind::Tree)
            NLBreak::Tree(world, e);
        else if (s.kind == NLBreak::Kind::Fence)
            NLBreak::Rail(world, f, &e);
        else
            for (auto& r : Cache->Sources)
                NLBreak::Slice(r, f, &e);
        if (e.Shell)
            e.Shell->Start(world, f);
        // A later round can pass through an earlier recess. Crop its back
        // and returns too, otherwise a phantom wall survives in the gap.
        if (s.form != nl::BreakSite::Opening) {
            for (int i = 0; i < j; ++i) {
                auto& prior = done[i];
                if (!prior.Ruins || prior.Key.kind == NLBreak::Kind::Tree)
                    continue;
                for (int32 k = 0; k < prior.Ruins->GetNumSections(); ++k) {
                    NLBreak::FRecord old;
                    old.Mesh = prior.Ruins;
                    old.Section = k;
                    NLBreak::FCut discard;
                    if (NLBreak::Slice(old, f, &discard)) {
                        e.Changes += discard.Changes;
                        e.Surface += discard.Surface;
                    }
                }
            }
        }
        if (instant)
            e.Time = 3.0;
        NLBreak::Rubble(e, world);
        if (instant && s.kind == NLBreak::Kind::Tree)
            NLBreak::Topple(e);
        UE_LOG(LogTemp, Display,
               TEXT("N219 DAMAGE %d kind=%d obstacle=%d changes=%d cut=%.3f glass=%.3f through=%d restore=%d"),
               j, int(s.kind), s.index, e.Changes, e.Surface, e.GlassArea, int(s.through), int(instant));
    }
    if (done.IsEmpty())
        return;
    NLBreak::FFragments debris;
    for (auto& e : done) {
        if (e.Time >= 3.0)
            continue;
        e.Time = instant ? 3.0 : FMath::Min(3.0, e.Time + dt);
        if (e.Key.kind == NLBreak::Kind::Tree)
            NLBreak::Topple(e);
        if (e.Shell) {
            const NLBreak::FFrame frame(e.Key);
            for (auto& bay : e.Shell->Bays)
                bay.Drop(frame, e.Time);
            if (e.Time >= 2.7)
                e.Shell.Reset();
        }
        if (e.Time < 2.95)
            NLBreak::Airborne(debris, e, game.Weather);
    }
    if (debris.Flying)
        Cache->Spray = debris.Commit(world, Cache->Spray, true);
    else if (Cache->Flying && Cache->Spray)
        Cache->Spray->SetVisibility(false);
    Cache->Flying = debris.Flying;
}

int32 FNLBreakView::Count() const {
    return Cache ? Cache->Done.Num() : 0;
}

bool FNLBreakView::Glass(int32 i) const {
    return Cache && Cache->Done.IsValidIndex(i) && Cache->Done[i].GlassArea > 0.005;
}

double FNLBreakView::Area(int32 i) const {
    return Cache && Cache->Done.IsValidIndex(i) ? Cache->Done[i].Surface : 0.0;
}

float FNLBreakView::TreeTilt(int32 i) const {
    return Cache && Cache->Done.IsValidIndex(i) ? Cache->Done[i].Tilt : 0.0f;
}

int32 FNLBreakView::Modified(int32 i) const {
    return Cache && Cache->Done.IsValidIndex(i) ? Cache->Done[i].Changes : 0;
}

int32 FNLBreakView::Debris() const {
    return Cache ? Cache->Flying : 0;
}
