#include "Interior.h"
#include "NingliuMode.h"
#include "Components/SceneComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Actor.h"

namespace {
// Small local procedural sections in centimetres. X forward, Y right, Z up.
// Every panel uses the same atlas, including the station diagrams and the dash digits.
const FVector Fwd(1, 0, 0), Side(0, 1, 0), Up(0, 0, 1);
constexpr uint32 Charcoal = 0x18212a, Slate = 0x39485b, Black = 0x101820, Chrome = 0x98a9af, Aqua = 0x5ed8cb;

struct FInteriorGeometry {
    FProcMeshSection Part;

    FInteriorGeometry() { Part.bEnableCollision = false; }

    void Vertex(const FVector& P, const FVector& N, const FVector& T, uint32 Color, double U, double V) {
        FProcMeshVertex A;
        A.Position = P;
        A.Normal = N;
        A.Tangent = FProcMeshTangent(T, false);
        A.Color = FNLScene::Color(Color).ToFColor(false);
        A.UV0 = FVector2D(U, V);
        Part.ProcVertexBuffer.Add(A);
        Part.SectionLocalBox += P;
    }

    void Face(FVector C, FVector R, FVector H, uint32 Color = 0xffffff, double X = 0, double Y = 0,
              double W = 1, double D = 1) {
        const uint32 I = uint32(Part.ProcVertexBuffer.Num());
        const FVector N = -FVector::CrossProduct(R, H).GetSafeNormal(), T = R.GetSafeNormal();
        const double U = X / 1024.0, V = Y / 2048.0, U1 = (X + W) / 1024.0, V1 = (Y + D) / 2048.0;
        Vertex(C - R - H, N, T, Color, U, V1);
        Vertex(C + R - H, N, T, Color, U1, V1);
        Vertex(C + R + H, N, T, Color, U1, V);
        Vertex(C - R + H, N, T, Color, U, V);
        Part.ProcIndexBuffer.Append({I, I + 1, I + 2, I + 2, I + 3, I});
    }

    void Box(uint32 Color, FVector C, FVector Size, double Pitch = 0) {
        const FRotator Rot(Pitch, 0, 0);
        const FVector X = Rot.RotateVector(Fwd) * (0.5 * Size.X), Z = Rot.RotateVector(Up) * (0.5 * Size.Z),
                      Y = Side * (0.5 * Size.Y);
        Face(C - X, Y, Z, Color);
        Face(C + X, -Y, Z, Color);
        Face(C - Y, Z, X, Color);
        Face(C + Y, -Z, X, Color);
        Face(C + Z, Y, X, Color);
        Face(C - Z, -Y, X, Color);
    }

    void Rim(double Radius) {
        constexpr int32 Slices = 64, Rings = 12;
        const int32 Start = Part.ProcVertexBuffer.Num();
        for (int32 J = 0; J < Slices; J++) {
            const double A = nl::tau * J / Slices;
            const FVector Axis = Side * std::sin(A) + Up * std::cos(A),
                          T = Side * std::cos(A) - Up * std::sin(A);
            for (int32 K = 0; K < Rings; K++) {
                const double B = nl::tau * K / Rings;
                const FVector N = Axis * std::cos(B) + Fwd * std::sin(B);
                Vertex(Axis * Radius + N * 1.87, N, T, J == 0 ? Aqua : Black, 0, 0);
                const uint32 I = Start + J * Rings, L = Start + ((J + 1) % Slices) * Rings, M = (K + 1) % Rings;
                Part.ProcIndexBuffer.Append({I + K, L + K, L + M, L + M, I + M, I + K});
            }
        }
    }
};

USceneComponent* Anchor(FNLScene& Scene, USceneComponent* Parent) {
    auto* A = NewObject<USceneComponent>(Scene.Host);
    A->SetMobility(EComponentMobility::Movable);
    A->SetupAttachment(Parent);
    A->RegisterComponent();
    return A;
}

UProceduralMeshComponent* Surface(FNLScene& Scene, USceneComponent* Parent,
                                  UMaterialInstanceDynamic* Material) {
    auto* P = NewObject<UProceduralMeshComponent>(Scene.Host);
    P->SetMobility(EComponentMobility::Movable);
    P->SetupAttachment(Parent);
    P->SetCanEverAffectNavigation(false);
    P->SetGenerateOverlapEvents(false);
    P->SetCastShadow(false);
    P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    P->SetMaterial(0, Material);
    P->RegisterComponent();
    return P;
}

void DashboardShell(FInteriorGeometry& G, bool Bus) {
    const double Mid = Bus ? 41.0 : 33.3, Half = Bus ? 97.4 : 83.5, Height = Bus ? -39.0 : -29.1;
    const double Front = Bus ? 121.3 : 98.9, Rear = Bus ? -412.0 : -189.0, Roof = Bus ? 56.0 : 24.5;
    const double Depth = Front - Rear, Centre = (Front + Rear) * 0.5;
    // Leave a real gap for the rim and the driver's knuckles.
    G.Box(Charcoal, {Front * 0.845, Mid, Height - 14.3}, {Front * 0.36, 2 * Half, 28});
    G.Box(Slate, {Front * 0.647, Mid, Height - 19.5}, {3.6, 2 * Half, 25.4});
    G.Box(Chrome, {Front * 0.627, Mid, Height - 9.6}, {0.9, 2 * Half, 1.2});
    G.Box(Aqua, {Front * 0.624, Mid, Height - 11.6}, {0.6, 2 * Half, 0.4});
    G.Box(Black, Bus ? FVector(63.4, 0.0, -57.6) : FVector(54.0, 0.0, -42.7),
          FVector(Bus ? 39.0 : 20.0, 6.3, 6.3), Bus ? -38.96 : -20.05);
    G.Box(Black, {Centre, Mid, Height - 60.1}, {Depth, 2 * Half, 17});
    G.Box(0x636d76, {(Rear + Front * 0.5) * 0.5, Mid, Roof + 6}, {Front * 0.5 - Rear, 2 * Half, 9});
    for (double S : {-1.0, 1.0}) {
        const double L = Mid + S * Half, Slant = Bus ? 7.0 : 47.0;
        G.Box(Slate, {Centre, L, Height - 24.4}, {Depth, 10.4, 48});
        G.Box(Black, {Centre, L, Height}, {Depth, 12.1, 4});
        G.Box(Charcoal, {Front - Slant * 0.5, L, (Roof + Height) * 0.5},
              {7.7, 7.8, std::hypot(Roof - Height, Slant) + 9.4},
              FMath::RadiansToDegrees(std::atan2(Slant, Roof - Height)));
        G.Box(Slate, {-38, L, (Roof + Height) * 0.5}, {11.3, 7.9, Roof - Height});
        G.Box(Slate, {Rear, L, (Roof + Height) * 0.5}, {15.5, 12.4, Roof - Height});
        G.Box(Black, {Front * 0.65, Mid + S * (Half - 18), Height + 0.24}, {3.9, 18.5, 0.51});
        for (int32 K = 0; K < 5; K++)
            G.Box(Slate, {Front * 0.65, Mid + S * (Half - 18) + (K - 2) * 3.1, Height + 0.55},
                  {3.8, 0.43, 0.31});
    }
    G.Box(Black, {Rear, Mid, Height - 19}, {15, 2 * Half, 45});
    G.Box(Slate, {Rear + 33, Mid, Height - 26.8}, {22.5, Half * 1.71, 40});
    if (!Bus) {
        G.Box(0x246778, {141.3, Mid, -39.2}, {96.9, 157.6, 13}, -6.59);
        G.Box(Black, {96.6, Mid, -31.1}, {8.5, 161.7, 5.2}, -10.3);
    }
    const FVector CentrePanel(Bus ? 83.0 : 75.0, 0, Bus ? -27.6 : -20.5);
    const double PanelTilt = -13.75;
    G.Box(Charcoal, CentrePanel, {5.6, 42.3, 15.6}, PanelTilt);
    G.Box(Chrome, CentrePanel + FRotator(PanelTilt, 0, 0).RotateVector(Fwd) * -2.88, {0.21, 39.9, 13.3},
          PanelTilt);
}

void InstrumentFace(FInteriorGeometry& G, bool Bus, int32 Kph, bool Reverse) {
    const FRotator Rot(-13.75, 0, 0);
    const FVector N = -Rot.RotateVector(Fwd), H = Rot.RotateVector(Up);
    const FVector C = FVector(Bus ? 83.0 : 75.0, 0, Bus ? -27.6 : -20.5) + N * 3.2;
    G.Face(C, Side * 19.55, H * 6.45, 0xffffff, Bus ? 515 : 3, 1539, 506, 186);
    const FString Text = FString::FromInt(Kph);
    auto Digit = [&](int32 Id, double Y, double Z, double Scale) {
        G.Face(C + Side * Y + H * Z + N * 0.056, Side * (2.48 * Scale), H * (4.11 * Scale), 0xffffff,
               64 * Id + 1.0, 1746, 62, 108);
    };
    for (int32 J = 0; J < Text.Len(); J++)
        Digit(Text[J] - '0', (J - (Text.Len() - 1) * 0.5) * 4.13, 1.1, 1.0);
    Digit(Reverse ? 11 : 10, -11.82, 0.02, 0.62);
    const double Fraction = nl::clamp(Kph / (Bus ? 80.0 : 141.0), 0.0, 1.0);
    if (Fraction > 0.002)
        G.Face(C + Side * (8.5 * Fraction - 8.5) - H * 4.73 + N * 0.07, Side * (8.5 * Fraction), H * 0.13,
               0xffffff, 10, 1884, 200, 47);
}

void DoorDisplays(FInteriorGeometry& G, int32 Row) {
    // The physical route signs above the door have a 46° tilt in the saloon mesh.
    for (double S : {-1.0, 1.0}) {
        const FVector R = Fwd * (-S);
        const FVector H = (Up * 0.694 - Side * (0.72 * S)).GetSafeNormal();
        const FVector Normal = -FVector::CrossProduct(R, H);
        for (double X : {-720.0, -240.0, 240.0, 720.0})
            G.Face(FVector(X, S * 111.2, 208.4) + Normal * 1.12, R * 85.95, H * 10.55, 0xffffff, 2,
                   128 * Row + 2, 1020, 124);
    }
    G.Face({-938.0, 0, 217.9}, -Side * 67.0, Up * 8.96, 0xffffff, 2, 128 * Row + 2, 1020, 124);
}

void Sit(FNLRig& Passenger, const nl::Pose& Rail, double Across, double Along, double Time) {
    nl::Pose P = Rail;
    P.p += nl::front(Rail.ang) * Along + nl::right(Rail.ang) * (0.984 * Across);
    P.h += 0.535 - (Passenger.Asset == TEXT("female") ? 0.858 : 0.916);
    P.ang = nl::turn(P.ang - Across * nl::tau * 0.25);
    Passenger.Pose(P);
    Passenger.Walk(0, 0, Time, false, true, false);
    Passenger.Bone(TEXT("torso"), -0.058 + 0.017 * std::sin(Time * 0.94));
    Passenger.Bone(TEXT("head"), -0.125 + 0.04 * std::sin(Time * 0.73), 0.01, 0.131 * std::sin(Time * 0.88));
    for (double S : {-1.0, 1.0}) {
        Passenger.Bone(S < 0 ? TEXT("thighL") : TEXT("thighR"), 1.48, 0.044 * S);
        Passenger.Bone(S < 0 ? TEXT("shinL") : TEXT("shinR"), -1.59);
        Passenger.Bone(S < 0 ? TEXT("footL") : TEXT("footR"), 0.108);
        Passenger.Bone(S < 0 ? TEXT("upperArmL") : TEXT("upperArmR"), 0.265, 0.016 * S);
        Passenger.Bone(S < 0 ? TEXT("foreArmL") : TEXT("foreArmR"), 1.144, 0, -0.39 * S);
    }
}
} // namespace

void FNLInterior::Dashboard(ANingliuMode& M, int32 Index, const nl::Vehicle& Vehicle) {
    auto& Interior = Cabins[Index];
    auto& Scene = M.Scene;
    const bool Bus = Index == 1;
    if (!Interior.Root) {
        Interior.Root = Anchor(Scene, Scene.Host->GetRootComponent());
        auto* Upholstery = Scene.Material(TEXT("solid"), true);
        Upholstery->SetScalarParameterValue(TEXT("Emit"), 0.085f);
        auto* Body = Surface(Scene, Interior.Root, Upholstery);
        FInteriorGeometry Shell;
        DashboardShell(Shell, Bus);
        Body->SetProcMeshSection(0, Shell.Part);
        auto* Hub = Anchor(Scene, Interior.Root);
        Hub->SetRelativeLocationAndRotation(FVector(Bus ? 50.0 : 45.5, 0, Bus ? -46.8 : -39.6),
                                            FRotator(Bus ? -38.96 : -20.05, 0, 0));
        Interior.Wheel = Surface(Scene, Hub, Upholstery);
        FInteriorGeometry Wheel;
        const double Radius = Bus ? 22.1 : 17.8;
        Wheel.Rim(Radius);
        Wheel.Box(Charcoal, {0, 0, 0}, {3.3, 1.99 * Radius, 4.1});
        Wheel.Box(Chrome, {-0.1, 0, -2.1}, {3.7, 1.95 * Radius, 0.5});
        Wheel.Box(Charcoal, {-1.2, 0, 0}, {4.9, 15.4, 9.7});
        Interior.Wheel->SetProcMeshSection(0, Wheel.Part);
        if (ScreenMaterial)
            Interior.Gauge = Surface(Scene, Interior.Root, ScreenMaterial);
    }
    if (!Interior.Root->IsVisible())
        Interior.Root->SetVisibility(true, true);
    const auto& P = Vehicle.pose;
    const nl::V Eye = P.p + nl::front(P.ang) * (Bus ? 1.64 : 0.345) + nl::right(P.ang) * (Bus ? -0.41 : -0.333);
    Interior.Root->SetWorldLocationAndRotation(FNLScene::World(Eye, P.h + (Bus ? 1.92 : 1.171)),
                                               FRotator(FMath::RadiansToDegrees(Vehicle.pitch),
                                                        FMath::RadiansToDegrees(P.ang),
                                                        FMath::RadiansToDegrees(Vehicle.roll)));
    Interior.Wheel->SetRelativeRotation(
        FRotator(0, 0, FMath::RadiansToDegrees(nl::ride::wheelTurn(Vehicle.steer))));
    const int32 Kph = FMath::Clamp(FMath::RoundToInt(std::abs(Vehicle.speed) * 3.6), 0, 999);
    const bool Reverse = Drive.reversing(M.Sim->driving) && !M.Flight.flying;
    const int32 Reading = Kph + (Reverse ? 1000 : 0);
    if (Interior.Gauge && Reading != Interior.LastReading) {
        FInteriorGeometry Display;
        InstrumentFace(Display, Bus, Kph, Reverse);
        Interior.Gauge->SetProcMeshSection(0, Display.Part);
        Interior.LastReading = Reading;
    }
}

void FNLInterior::Metro(ANingliuMode& M) {
    const auto& Train = *M.Train;
    const bool Shown = Train.phase != nl::S8::Gone && M.Page != ENLPage::Home && M.Page != ENLPage::Profile;
    const auto Rail = Shown ? Train.car() : nl::Pose{};
    const bool Nearby = Shown && (M.bRide || (M.Sim->focus().p - Rail.p).size2() < 85.0 * 85.0);
    if (TrainSigns && TrainSigns->IsVisible() != Nearby)
        TrainSigns->SetVisibility(Nearby);
    if (Nearby && ScreenMaterial) {
        if (!TrainSigns)
            TrainSigns = Surface(M.Scene, M.Scene.Host->GetRootComponent(), ScreenMaterial);
        TrainSigns->SetWorldLocationAndRotation(FNLScene::World(Rail),
                                                FRotator(0, FMath::RadiansToDegrees(Rail.ang), 0));
        int32 Stop = Train.target;
        if (Train.phase == nl::S8::Departing)
            Stop = 1 - Stop;
        const int32 Status =
            Train.phase == nl::S8::Closing
                ? 2
                : (Train.phase == nl::S8::DoorsOpening || Train.phase == nl::S8::Waiting ? 1 : 0);
        const int32 Route = (Train.direction < 0 ? 6 : 0) + Stop * 3 + Status;
        if (LastRoute != Route) {
            FInteriorGeometry Signs;
            DoorDisplays(Signs, Route);
            TrainSigns->SetProcMeshSection(0, Signs.Part);
            LastRoute = Route;
        }
    }
    constexpr int32 Styles[]{3, 4, 6, 1};
    constexpr double Across[]{1.0, -1.0, 1.0, -1.0}, Along[]{4.096, -0.704, -5.504, 5.504};
    for (int32 I = 0; I < 4; I++) {
        auto& R = Passengers[I];
        const bool Visible = Nearby && (I < 2 || M.Quality > 0);
        if (!Visible) {
            R.Show(false);
            continue;
        }
        const int32 Style = Styles[I];
        const bool Dress = !R.Root || !R.Root->IsVisible();
        if (!R.Root)
            R = M.Scene.Rig((Style & 1) ? TEXT("female") : TEXT("male"));
        R.Show(true);
        if (Dress)
            M.Scene.Outfit(R, Style, (Style * 3 + 2) % 4, Style / 3, 5, Style % 4 == 3);
        Sit(R, Rail, Across[I], Along[I], M.WorldTime + I * 1.76);
    }
}

void FNLInterior::Tick(ANingliuMode& M) {
    if (!M.bReady || !M.Sim || !M.Train || !M.Scene.Host)
        return;
    if (!bAtlasRequested) {
        bAtlasRequested = true;
        // Transit wall graphics and stone share a 4k atlas, with separate lighting.
        if (M.Scene.Materials.Contains(TEXT("metrohall"))) {
            if (UTexture2D* Hall = M.Scene.Texture(TEXT("metrohall.png"))) {
                auto* Maps = M.Scene.Material(TEXT("metrohall"));
                Maps->SetTextureParameterValue(TEXT("Pattern"), Hall);
                Maps->SetScalarParameterValue(TEXT("Emit"), 0.55f);
                Maps->SetScalarParameterValue(TEXT("Specular"), 0.16f);
                auto* Stone = M.Scene.Material(TEXT("metrotiles"));
                Stone->SetTextureParameterValue(TEXT("Pattern"), Hall);
                Stone->SetScalarParameterValue(TEXT("Roughness"), 0.34f);
                Stone->SetScalarParameterValue(TEXT("Specular"), 0.38f);
                Stone->SetScalarParameterValue(TEXT("Emit"), 0.077f);
            }
        }
        if (UTexture2D* Atlas = M.Scene.Texture(TEXT("interior.png"))) {
            ScreenMaterial = M.Scene.Material(TEXT("solid"), true);
            ScreenMaterial->SetTextureParameterValue(TEXT("Pattern"), Atlas);
            ScreenMaterial->SetScalarParameterValue(TEXT("Roughness"), 0.54f);
            ScreenMaterial->SetScalarParameterValue(TEXT("Specular"), 0.13f);
        }
    }
    if (ScreenMaterial && std::abs(M.Scene.Solar - LastSolar) > 0.01) {
        LastSolar = M.Scene.Solar;
        ScreenMaterial->SetScalarParameterValue(TEXT("Emit"), float(0.76 - 0.29 * LastSolar));
    }
    const bool Driving = M.bFirst && !M.bRide && M.Sim->driving >= 0 && M.Page != ENLPage::Photo &&
                         M.Page != ENLPage::Home && M.Page != ENLPage::Profile;
    const auto* V = Driving ? &M.Sim->cars[M.Sim->driving] : nullptr;
    for (int32 I = 0; I < 2; I++) {
        if (V && static_cast<int32>(V->type) == I)
            Dashboard(M, I, *V);
        else if (Cabins[I].Root && Cabins[I].Root->IsVisible())
            Cabins[I].Root->SetVisibility(false, true);
    }
    Metro(M);
}
