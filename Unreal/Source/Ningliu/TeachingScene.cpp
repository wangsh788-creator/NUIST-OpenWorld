#include "TeachingScene.h"
#include "NingliuMode.h"
#include "ProceduralMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/PointLight.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"

namespace {
namespace teaching {
enum Finish : int {
    Matte,
    Steel,
    Window,
    Letter,
    Panel,
    Luminous,
    Flooring,
    Shade,
    LibraryArt,
    MingdeArt,
    CommonsArt,
    StudyArt,
    OufangArt,
    OufangScreen,
    ChangwangArt,
    ChangwangScreen,
    FinishCount
};

constexpr uint32 White = 0xffffff, Charcoal = 0x354149, Aluminium = 0xaab4b3, Wood = 0xb3804b,
                 SteelBlue = 0x456175;

struct Theme {
    uint32 wall, trim, base, accent, accent2, desk, chair, door, floor, tile;
};

const Theme& palette(int index) {
    static constexpr Theme oufang = {0xf5f2e9, 0xd2dce1, 0x65717c, 0x155378, 0xc8904f,
                                     0xd6ad76, 0x246475, 0x986644, 0xe3e3db, 0xabaea9};
    if (index == nl::oufangSite)
        return oufang;
    static constexpr Theme changwang = {0xeff3f2, 0xcad9d9, 0x425867, 0x12636f, 0xe6b665,
                                        0xc89262, 0x1c525e, 0x946147, 0xe1e7e6, 0xb1bdbf};
    if (index == nl::changwangSite)
        return changwang;
    static constexpr Theme hues[] = {
        {0xf6ecd8, 0xe4c6a2, 0x84634f, 0x286260, 0xd3944c, 0xd6ae77, 0x326463, 0x925d3c, 0xe7ded1, 0xb3a390},
        {0xe7edf1, 0xc0d4e1, 0x687482, 0x23496e, 0xd69b47, 0xbac7ce, 0x2a5a78, 0x79533a, 0xe0e4e6, 0xa5b7be},
        {0xf4e9df, 0xdcc4b3, 0x80564a, 0x83452e, 0xdca458, 0xdbb685, 0x485967, 0x814b36, 0xe5dacf, 0xcbb8a7},
        {0xeddecb, 0xc19a74, 0x643a31, 0x883934, 0xd59c55, 0xc4945d, 0x963e36, 0x734332, 0xdac6aa, 0x946944},
        {0xf0e7cd, 0xd4d1b1, 0x695e49, 0x315d49, 0xce9655, 0xb68555, 0x467262, 0x79432b, 0xe1daca, 0xad9a88},
        {0xe3edec, 0xc0d5cf, 0x4a605e, 0x236480, 0xe2934a, 0xd2bc90, 0x326486, 0x7d5642, 0xdde5e1, 0xadc6c5},
        {0xe7decb, 0xd1bd97, 0x754527, 0x19514f, 0xd1a454, 0xb57949, 0x1c504b, 0x754527, 0xddd1bc, 0xbcb29e}};
    return hues[index >= 0 && index < nl::interiorCount ? index : 0];
}

struct UVRect {
    double l = 0, t = 0, r = 1, b = 1;
};

namespace libraryMesh {
UVRect print(int id);
}

UVRect tile(int id) {
    int w = 256, h = 64, row = 3072;
    if (id < 12) {
        w = 1024;
        h = 512;
        row = 0;
    } else if (id < 36) {
        w = 512;
        h = 256;
        row = 1536;
        id -= 12;
    } else if (id < 68) {
        h = 384;
        row = 2304;
        id -= 36;
    } else if (id < 260)
        id -= 68;
    else {
        h = 256;
        row = 3840;
        id -= 260;
    }
    const int x = id % (4096 / w) * w, y = row + id / (4096 / w) * h;
    const double inset = h > 200 ? 3.5 : 1.8;
    return {(x + inset) / 4096.0, (y + inset) / 4096.0, (x + w - inset) / 4096.0, (y + h - inset) / 4096.0};
}

uint32 tone(uint32 c, double f) {
    auto v = [&](uint32 value) {
        return uint32(nl::clamp((value & 255) * f, 0.0, 255.0));
    };
    return v(c >> 16) << 16 | v(c >> 8) << 8 | v(c);
}

UProceduralMeshComponent* mesh(FNLScene& s, bool shade = true) {
    auto* c = NewObject<UProceduralMeshComponent>(s.Host);
    c->SetupAttachment(s.Host->GetRootComponent());
    c->SetMobility(EComponentMobility::Movable);
    c->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    c->SetCanEverAffectNavigation(false);
    c->SetGenerateOverlapEvents(false);
    c->SetCastShadow(shade);
    c->RegisterComponent();
    return c;
}

// Coordinates below are x east, y south, z up in the building's local frame.
// Each material is submitted once per layer, never once per chair or tile.
struct Geometry {
    FProcMeshSection sets[FinishCount];
    const Theme& theme;
    const bool inLibrary;

    explicit Geometry(int site) : theme(palette(site)), inLibrary(site == nl::librarySite) {
        for (auto& s : sets)
            s.bEnableCollision = false;
    }

    static FVector ue(FVector v) { return FVector(-v.Y, v.X, v.Z); }

    void face(FVector a, FVector b, FVector c, FVector d, uint32 color, Finish style = Matte,
              UVRect uv = UVRect{}, double bottom = 1.0) {
        auto& part = sets[style];
        const auto n = ue(FVector::CrossProduct(b - a, d - a).GetSafeNormal());
        const auto tangent = ue((b - a).GetSafeNormal());
        const uint32 idx = part.ProcVertexBuffer.Num();
        FProcMeshVertex v;
        v.Normal = n;
        v.Tangent = FProcMeshTangent(tangent, false);
        const auto col = FNLScene::Color(color);
        v.Color = col.ToFColor(false);
        auto add = [&](FVector p, double u, double t) {
            v.Position = ue(p) * 100.0;
            v.UV0 = {u, t};
            part.SectionLocalBox += v.Position;
            part.ProcVertexBuffer.Add(v);
        };
        add(a, uv.l, uv.t);
        add(b, uv.r, uv.t);
        if (bottom != 1.0) {
            v.Color = (col * float(bottom)).ToFColor(false);
            v.Color.A = 255;
        }
        add(c, uv.r, uv.b);
        add(d, uv.l, uv.b);
        part.ProcIndexBuffer.Append({idx, idx + 2, idx + 1, idx, idx + 3, idx + 2});
    }

    void box(double x, double v, double h, double w, double d, double height, uint32 color, Finish mat = Matte,
             bool bottom = true, double grad = 0.88) {
        if (w <= 0.0001 || d <= 0.0001 || height <= 0.0001)
            return;
        double l = x - 0.5 * w, r = x + 0.5 * w, n = v - 0.5 * d, s = v + 0.5 * d, z = h + height;
        const FVector an(l, n, h), bn(r, n, h), cs(r, s, h), ds(l, s, h), A(l, n, z), B(r, n, z), C(r, s, z),
            D(l, s, z);
        face(A, B, C, D, color, mat);
        if (bottom)
            face(ds, cs, bn, an, tone(color, 0.86), mat);
        face(D, C, cs, ds, color, mat, {}, grad);
        face(B, A, an, bn, color, mat, {}, grad);
        const auto edge = tone(color, 0.962);
        face(C, B, bn, cs, edge, mat, {}, grad);
        face(A, D, ds, an, edge, mat, {}, grad);
    }

    // 0 faces south, 1 east, 2 north, 3 west.
    void art(UVRect uv, double x, double v, double h, double w, double height, int direction,
             Finish style = Letter, uint32 color = White, double open = 1.0) {
        const FVector p(x, v, h), r = (direction == 0   ? FVector(1, 0, 0)
                                       : direction == 1 ? FVector(0, -1, 0)
                                       : direction == 2 ? FVector(-1, 0, 0)
                                                        : FVector(0, 1, 0)) *
                                      (w * 0.5);
        const FVector top(0, 0, height * 0.5), base(0, 0, height * (0.5 - open));
        uv.b = nl::mix(uv.t, uv.b, open);
        face(p - r + top, p + r + top, p + r + base, p - r + base, color, style, uv);
    }

    void art(int id, double x, double v, double h, double w, double height, int direction,
             Finish style = Letter, uint32 color = White, double open = 1.0) {
        if (inLibrary && id >= 52 && id < 59)
            art(libraryMesh::print(40 + id - 52), x, v, h, w, height, direction, LibraryArt, color, open);
        else
            art(tile(id), x, v, h, w, height, direction, style, color, open);
    }

    void paper(int id, double x, double v, double h, double w, double d, uint32 color = White,
               double yaw = 0.0) {
        const FVector p(x, v, h), u(std::sin(yaw) * w * 0.5, -std::cos(yaw) * w * 0.5, 0.0),
            z(std::cos(yaw) * d * 0.5, std::sin(yaw) * d * 0.5, 0.0);
        face(p - u - z, p + u - z, p + u + z, p - u + z, color, Letter, tile(id));
    }

    void rod(FVector a, FVector b, double r, uint32 color, Finish mat = Matte, int sides = 6, double end = -1.0,
             bool cap = false) {
        const auto axis = (b - a).GetSafeNormal();
        if (axis.IsNearlyZero())
            return;
        auto u = FVector::CrossProduct(axis, std::abs(axis.Z) < 0.9 ? FVector::UpVector : FVector::RightVector)
                     .GetSafeNormal();
        auto v = FVector::CrossProduct(axis, u);
        FVector one = u;
        for (int j = 1; j <= sides; ++j) {
            const double t = j * nl::tau / sides;
            FVector two = u * std::cos(t) + v * std::sin(t);
            double r2 = end < 0 ? r : end;
            face(a + one * r, a + two * r, b + two * r2, b + one * r2, color, mat);
            if (cap)
                face(b + one * r2, b + two * r2, b, b, color, mat);
            one = two;
        }
    }

    void finish(UProceduralMeshComponent* comp, const TArray<UMaterialInstanceDynamic*>& mats,
                const nl::TeachingSite& site, double base) {
        comp->SetRelativeLocationAndRotation(FNLScene::World(site.center, base),
                                             FRotator(0, FMath::RadiansToDegrees(site.yaw), 0));
        comp->ClearAllMeshSections();
        for (int k = 0; k < FinishCount; ++k)
            if (sets[k].ProcIndexBuffer.Num()) {
                comp->SetProcMeshSection(k, sets[k]);
                comp->SetMaterial(k, mats[k]);
            }
        comp->SetVisibility(true);
    }
};

#include "SchoolRooms.inl"
#include "SchoolHall.inl"
#include "LibraryScene.inl"
#include "Term/CoffeeWindow.inl"
#include "CommonsScene.inl"
}
}

void FNLSchoolScene::Init(FNLScene& scene) {
    using namespace teaching;
    Interior = mesh(scene);
    Equipment = mesh(scene, false);
    Movement = mesh(scene, false);
    UTexture2D* atlas = scene.Texture(TEXT("academy.png"));
    // Contact shading for desks and feet. Computed once and shared across all wings.
    constexpr int k = 64;
    auto* shade = scene.Pin(UTexture2D::CreateTransient(k, k, PF_B8G8R8A8));
    shade->SRGB = true;
    shade->NeverStream = true;
    shade->Filter = TF_Bilinear;
    auto& bytes = shade->GetPlatformData()->Mips[0].BulkData;
    auto* pixels = static_cast<FColor*>(bytes.Lock(LOCK_READ_WRITE));
    for (int v = 0; v < k; v++)
        for (int u = 0; u < k; u++) {
            const double x = (u + 0.5) * 2.0 / k - 1.0, y = (v + 0.5) * 2.0 / k - 1.0;
            pixels[u + v * k] = {255, 255, 255, uint8(255.0 * nl::ease(std::max(0.0, 1.0 - x * x - y * y)))};
        }
    bytes.Unlock();
    shade->UpdateResource();
    const float glow[] = {0.162f, 0.092f, 0.038f, 0.316f, 0.825f, 2.06f, 0.146f, 0.0f,
                          0.481f, 0.452f, 0.56f,  0.34f,  0.36f,  0.88f, 0.34f,  0.87f};
    static_assert(sizeof(glow) / sizeof(glow[0]) == FinishCount);
    for (int i = 0; i < FinishCount; ++i) {
        auto* m = scene.Material(i == Window  ? TEXT("glass")
                                 : i == Shade ? TEXT("soft")
                                 : i == Steel ? TEXT("metal")
                                              : TEXT("solid"),
                                 true);
        if (i == Letter || i == Panel || i == Shade)
            m->SetTextureParameterValue(TEXT("Pattern"), i == Shade ? shade : atlas);
        if (i == CommonsArt)
            m->SetTextureParameterValue(TEXT("Pattern"), scene.Texture(TEXT("commons.png")));
        if (i == StudyArt)
            m->SetTextureParameterValue(TEXT("Pattern"), scene.Texture(TEXT("study_print.png")));
        if (i == OufangArt || i == OufangScreen)
            m->SetTextureParameterValue(TEXT("Pattern"), scene.Texture(TEXT("oufang.png")));
        if (i == ChangwangArt || i == ChangwangScreen)
            m->SetTextureParameterValue(TEXT("Pattern"), scene.Texture(TEXT("changwang_rooms.png")));
        if (i == MingdeArt)
            m->SetTextureParameterValue(TEXT("Pattern"), scene.Texture(TEXT("mingde_link.png")));
        if (i == LibraryArt)
            m->SetTextureParameterValue(TEXT("Pattern"), scene.Texture(TEXT("library_print.png")));
        if (i == Shade || i == Window)
            m->SetScalarParameterValue(TEXT("Alpha"), i == Shade ? 0.353f : 0.105f);
        if (i == Flooring || i == Steel)
            m->SetScalarParameterValue(TEXT("Roughness"), i == Steel ? 0.324f : 0.408f);
        m->SetScalarParameterValue(TEXT("Emit"), glow[i]);
        Paints.Add(m);
    }
    // Oufang already has a detailed outdoor vestibule in terrain.bin. Only
    // the original six schools and the library need separate facade panels.
    for (int i = 0; i < nl::interiorCount; ++i) {
        auto* portal = mesh(scene, false);
        nl::TeachingPlan p;
        p.site = i;
        Geometry door(i);
        if (p.library()) {
            libraryMesh::headers(door);
            libraryMesh::coffeeWindow(door);
        } else
            entrance(door, p, true);
        if (p.mingde())
            entrance(door, p, true, true);
        door.finish(portal, Paints, p.building(), p.base());
        portal->SetCullDistance(18000.0f);
        Portals.Add(portal);
    }
    Pendulum = mesh(scene);
    Geometry assembly(nl::oufangSite);
    oufangMesh::bob(assembly);
    assembly.finish(Pendulum, Paints, nl::oufang::building(), 0.0);
    Pendulum->SetVisibility(false);
    for (int j = 0; j < 9; j++) {
        auto* actor = scene.Host->GetWorld()->SpawnActor<APointLight>();
        auto* bulb = CastChecked<UPointLightComponent>(actor->GetLightComponent());
        bulb->SetMobility(EComponentMobility::Movable);
        bulb->SetCastShadows(false);
        bulb->SetSourceRadius(38.0f);
        bulb->SetSoftSourceRadius(50.0f);
        bulb->SetAttenuationRadius(536.0f);
        bulb->SetIntensity(0.0f);
        bulb->SetLightColor(FLinearColor(1.0f, 0.916f, 0.79f));
        Lamps.Add(actor);
    }
}

void FNLSchoolScene::Sit(FNLRig& actor, nl::Pose at, double time, bool writing) {
    // The pelvis rests on the seat. Upper legs extend under the desk and
    // forearms reach the desk instead of following the bicycle handlebars.
    const bool female = actor.Asset == TEXT("female");
    at.h += 0.552 - (female ? 0.858 : 0.916);
    actor.Pose(at);
    actor.Walk(0.0, 0.0, time, false, true, false);
    actor.Bone(TEXT("torso"), writing ? -0.164 : -0.061);
    actor.Bone(TEXT("head"), (writing ? -0.169 : 0.055) + 0.064 * std::sin(time * 1.134),
               0.013 * std::sin(time), 0.055 * std::sin(time * 0.81));
    for (int i : {0, 1}) {
        const double s = i ? 1.0 : -1.0, jitter = writing && i ? 0.054 * std::sin(time * 6.81) : 0.0;
        actor.Bone(i ? TEXT("thighR") : TEXT("thighL"), 1.491, -0.034 * s);
        actor.Bone(i ? TEXT("shinR") : TEXT("shinL"), -1.489);
        actor.Bone(i ? TEXT("footR") : TEXT("footL"), 0.006);
        actor.Bone(i ? TEXT("upperArmR") : TEXT("upperArmL"), 0.566 + jitter, -0.056 * s);
        actor.Bone(i ? TEXT("foreArmR") : TEXT("foreArmL"), 1.084 - jitter, 0.08 * s, -0.143 * s + jitter);
    }
    actor.TogglePart(TEXT("bag"), false);
}

void FNLSchoolScene::Draw(ANingliuMode& game, bool active) {
    using namespace teaching;
    const auto& p = game.School;
    auto& scene = game.Scene;
    const int site = active && p.active() ? p.site : -1;
    if (site < 0 && VisibleSite < 0)
        return;
    const bool exhibit = site == nl::oufangSite && p.level == p.entranceLevel();
    if (Pendulum->IsVisible() != exhibit)
        Pendulum->SetVisibility(exhibit);
    if (exhibit) {
        const auto& b = p.building();
        constexpr double a = oufangMesh::amplitude;
        const double omega = std::sqrt(9.81 / oufangMesh::length) / (1.0 + a * a / 16.0);
        const double roll = a * std::sin(game.Seconds * omega);
        const auto pivot = FNLScene::World(b.world(nl::oufang::pendulum), p.base() + b.rise - 0.357);
        Pendulum->SetRelativeLocationAndRotation(
            pivot, FRotator(0.0, FMath::RadiansToDegrees(b.yaw), FMath::RadiansToDegrees(roll)));
    }
    if (site != VisibleSite) {
        if (Portals.IsValidIndex(VisibleSite))
            Portals[VisibleSite]->SetVisibility(true);
        if (Portals.IsValidIndex(site))
            Portals[site]->SetVisibility(false);
        scene.ShowInterior(site);
    }
    if (site < 0) {
        for (auto* piece : {Interior, Equipment, Movement})
            piece->SetVisibility(false);
        for (auto* light : Lamps)
            light->GetLightComponent()->SetIntensity(0.0);
        for (auto& person : Classmates)
            person.Show(false);
        for (auto& person : Lecturers)
            person.Show(false);
        VisibleSite = VisibleLevel = -1;
        return;
    }
    const double now = game.Seconds;
    const auto& building = p.building();
    const int room = p.here();
    const int minute = int(game.CurrentTime());
    const bool change = VisibleSite != p.site || VisibleLevel != p.level ||
                        (p.social() && commonsMesh::period(minute) != commonsMesh::period(LastMinute));
    const int slide = room < 0 ? -1 : p.state(room).slide;
    if (change) {
        Geometry house(site);
        if (p.social())
            commonsMesh::make(house, p, commonsMesh::period(minute));
        else if (p.library())
            libraryMesh::interior(house, p);
        else
            architecture(house, p);
        house.finish(Interior, Paints, building, p.base());
        VisibleSite = site;
        VisibleLevel = p.level;
        MovingRoom = -1;
    }
    if (!change && room >= 0 && LastRoom == room && slide != LastSlide) {
        Unroll = slide >= 0;
        MovingRoom = room;
        LastMotion = now;
        MovingImage = Unroll ? slide : LastSlide;
        if (slide >= 0 && LastSlide >= 0)
            MovingRoom = -1;
    }
    if (change || Dirty) {
        Geometry gadgets(site);
        TArray<Bulb> sources;
        if (p.social())
            commonsMesh::furnish(gadgets, p, sources, game);
        else if (p.library())
            libraryMesh::lamps(gadgets, p, sources);
        else
            equipment(gadgets, p, sources);
        gadgets.finish(Equipment, Paints, building, p.base());
        Candidates.Reset();
        for (const auto& a : sources)
            Candidates.Add(FLamp{a.p, a.h, a.brightness, a.room});
    }
    if (change || Dirty || room != ActiveRoom) {
        const bool off = !p.library() && room >= 0 && p.state(room).dim;
        Paints[Matte]->SetScalarParameterValue(TEXT("Emit"), off ? 0.027f : 0.162f);
        Paints[Steel]->SetScalarParameterValue(TEXT("Emit"), off ? 0.023f : 0.092f);
        Paints[Letter]->SetScalarParameterValue(TEXT("Emit"), off ? 0.105f : 0.316f);
        Paints[StudyArt]->SetScalarParameterValue(TEXT("Emit"), off ? 0.089f : 0.34f);
        Paints[ChangwangArt]->SetScalarParameterValue(TEXT("Emit"), off ? 0.091f : 0.34f);
        Paints[OufangArt]->SetScalarParameterValue(TEXT("Emit"), off ? 0.093f : 0.36f);
        Paints[Flooring]->SetScalarParameterValue(TEXT("Emit"), off ? 0.026f : 0.146f);
    }
    if (change || Dirty || room != ActiveRoom || (LastLight - p.pos).size2() > 2.22 ||
        std::abs(p.smoothHeight - LastLightH) > 0.77) {
        LastLight = p.pos;
        LastLightH = p.smoothHeight;
        ActiveRoom = room;
        const double extra = p.social()              ? (nl::commons::kitchen(p.site) ? 1.2 : 0.0)
                             : building.auditorium() ? 3.94
                                                     : 0.0;
        Candidates.Sort(
            [&p](const FLamp& a, const FLamp& b) { return (a.pos - p.pos).size2() < (b.pos - p.pos).size2(); });
        for (int i = 0; i < Lamps.Num(); ++i) {
            auto* light = Lamps[i];
            auto* lamp = CastChecked<UPointLightComponent>(light->GetLightComponent());
            if (!Candidates.IsValidIndex(i)) {
                lamp->SetIntensity(0.0f);
                continue;
            }
            const auto& l = Candidates[i];
            double gain = l.power * (room == l.room ? 1.0 : 0.36);
            if (p.library())
                gain = l.power * (room == l.room || l.room < 0 ? 1.0 : 0.724);
            else if (room >= 0 && p.state(room).dim && l.room != room)
                gain *= 0.26;
            lamp->SetAttenuationRadius(float(545.0 + extra * 100.0));
            light->SetActorLocation(FNLScene::World(building.world(l.pos), p.base() + l.h));
            lamp->SetIntensity(float((496.0 + 201.0 * extra) * gain));
        }
    }
    if (change || (!p.library() && (Dirty || LastMinute != minute || MovingRoom >= 0 || LastRoom != room ||
                                    LastSlide != slide))) {
        Geometry film(site);
        double f = nl::ease(nl::clamp((now - LastMotion) / 0.514, 0.0, 1.0));
        if (f >= 1.0)
            MovingRoom = -1;
        if (!p.library() && !p.social())
            devices(film, p, game.CurrentTime(), MovingRoom, Unroll ? f : 1.0 - f, MovingImage);
        film.finish(Movement, Paints, building, p.base());
        LastMinute = minute;
        LastSlide = slide;
        LastRoom = room;
    }
    Dirty = false;
    // Reserve the same desks at all hours. A small visible classroom cast is
    // pooled, with a separate front-of-room teaching pose during lesson hours.
    int used = 0;
    if (room >= 0 || p.between < 0) {
        for (const auto& c : p.chairs) {
            if (c.person < 0 || used >= 23 || (c.room != room && (c.p - p.pos).size2() > 89.0))
                continue;
            if (Classmates.Num() == used)
                Classmates.Add(scene.Rig(used % 2 ? TEXT("female") : TEXT("male")));
            auto& body = Classmates[used];
            body.Show(true);
            scene.Dress(body, c.person);
            auto spot = nl::Pose{building.world(c.p), p.base() + p.desks[c.desk].top, p.seatedBearing(c)};
            Sit(body, spot, now + c.desk * 0.614 + used, std::sin(now * 0.59 + used * 12.0) > -0.331);
            game.SampleContact(body, nl::Role::Classmate,
                               uint32((p.site * 8 + p.level) * 65536 + int(&c - p.chairs.data())), spot);
            ++used;
        }
    }
    for (int j = used; j < Classmates.Num(); ++j)
        Classmates[j].Show(false);
    int staff = 0;
    if (nl::commons::kitchen(p.site)) {
        for (int j = 0; j < 3; ++j) {
            if (Lecturers.Num() == staff)
                Lecturers.Add(scene.Rig(staff % 2 ? TEXT("male") : TEXT("female")));
            auto& body = Lecturers[staff++];
            body.Show(true);
            scene.Dress(body, 3 + j);
            body.Pose({building.world(nl::commons::counter[j] + nl::V{0.64, -1.206}), p.base(),
                       nl::turn(building.yaw + nl::halfTurn + 0.05 * std::sin(now * 0.41 + j))});
            body.Walk(0.0, 0.0, now + j, false);
            body.TogglePart(TEXT("bag"), false);
            body.Bone(TEXT("head"), -0.18 + 0.074 * std::sin(now * 0.961 + j));
            body.Bone(TEXT("upperArmR"), 0.521 + 0.23 * std::sin(now * 1.141 + j), -0.15);
            body.Bone(TEXT("foreArmR"), 0.961 + 0.391 * std::cos(now * 1.982 + j));
        }
    } else if (p.library() && minute >= 450 && minute < 22 * 60) {
        if (!Lecturers.Num())
            Lecturers.Add(scene.Rig(TEXT("female")));
        auto& body = Lecturers[staff++];
        body.Show(true);
        scene.Dress(body, 6);
        body.Pose({building.world({0.0, 4.208}), p.base(), nl::turn(building.yaw + nl::halfTurn)});
        body.Walk(0.0, 0.0, now, false);
        body.TogglePart(TEXT("bag"), false);
        body.Bone(TEXT("head"), -0.169 + 0.074 * std::sin(now * 0.961));
        body.Bone(TEXT("upperArmR"), 0.426 + 0.106 * std::sin(now * 1.141), -0.124);
        body.Bone(TEXT("foreArmR"), 0.912 + 0.213 * std::cos(now * 1.972));
    } else if (!p.library() && !p.social() && minute >= 460 && minute <= 18 * 60 + 45) {
        for (int i = 0; i < int(p.rooms.size()); ++i) {
            const auto& r = p.rooms[i];
            if (!r.hasScreen() || (i != room && (r.lectern() - p.pos).size2() > 60.0))
                continue;
            auto at = r.lectern();
            at.x -= 0.604;
            if ((p.pos - at).size2() < 0.23)
                continue;
            if (Lecturers.Num() == staff)
                Lecturers.Add(scene.Rig(staff % 2 ? TEXT("male") : TEXT("female")));
            auto& body = Lecturers[staff];
            body.Show(true);
            scene.Dress(body, 5 + i % 3);
            body.TogglePart(TEXT("bag"), false);
            double beat = std::sin(now * 1.381 + i * 0.743);
            body.Pose({building.world(at), p.base() + (building.auditorium() ? 0.134 : 0.0),
                       building.yaw + nl::tau * 0.25 + 0.185 * beat});
            body.Walk(0, 0, now, false);
            body.Bone(TEXT("upperArmR"), 0.511 + 0.33 * beat, -0.26, 0.188);
            body.Bone(TEXT("foreArmR"), 0.96 + 0.264 * std::cos(now * 2.73));
            body.Bone(TEXT("upperArmL"), 0.372, 0.077);
            body.Bone(TEXT("foreArmL"), 0.763);
            game.SampleContact(body, nl::Role::Lecturer, uint32((p.site * 8 + p.level) * 64 + i),
                               {building.world(at), p.base() + (building.auditorium() ? 0.134 : 0.0),
                                building.yaw + nl::tau * 0.25 + 0.185 * beat});
            ++staff;
        }
    }
    for (int j = staff; j < Lecturers.Num(); ++j)
        Lecturers[j].Show(false);
}

#include "MeetingScene.inl"
