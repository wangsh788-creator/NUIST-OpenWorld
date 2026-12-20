#include "NingliuScene.h"
#include "AvatarHand.h"
#include "BikeFleet.h"
#include "GameFramework/Actor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "MeshUVChannelInfo.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "ProceduralMeshComponent.h"
#include "TeachingPlan.h"
#include "RideLenses.h"
#include "RideCabin.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonTypes.h"
#include "Serialization/BulkData.h"

namespace {
using FEntries = TArray<TSharedPtr<FJsonValue>>;
using FObj = TSharedPtr<FJsonObject>;
using FPoint = FVector3f;

FVector PointFrom(const FEntries& v) {
    return FVector(-v[2]->AsNumber() * 100, v[0]->AsNumber() * 100, v[1]->AsNumber() * 100);
}

FPoint Coordinates(const float* p, float scale) {
    return FPoint(-p[2] * scale, p[0] * scale, p[1] * scale);
}

struct FBuffer {
    const float* XYZ = nullptr;
    const float* N = nullptr;
    const float* UV = nullptr;
    const uint8* RGBA = nullptr;
    const uint32* Index = nullptr;
    int Count = 0, NumIndices = 0;
    bool SolidPaint = false;

    FColor getColor(int32 i) const {
        if (SolidPaint)
            return FColor::White;
        const uint8* c = RGBA + i * 4;
        return FColor(c[0], c[1], c[2], c[3]);
    }
};

FVector3f StableTangent(const FVector3f& n) {
    FVector3f ref = FMath::Abs(n.Y) < 0.95f ? FVector3f(0, 1, 0) : FVector3f(1, 0, 0);
    return (ref - n * FVector3f::DotProduct(ref, n)).GetSafeNormal();
}

UStaticMesh* MakeMesh(FNLScene& Scene, const FBuffer& B, UMaterialInterface* Surface) {
    FMeshDescription Mesh;
    FStaticMeshAttributes Attributes(Mesh);
    Attributes.Register();
    auto VV = Attributes.GetVertexPositions();
    auto NN = Attributes.GetVertexInstanceNormals();
    auto UV = Attributes.GetVertexInstanceUVs();
    auto TT = Attributes.GetVertexInstanceTangents();
    auto SS = Attributes.GetVertexInstanceBinormalSigns();
    auto CC = Attributes.GetVertexInstanceColors();
    UV.SetNumChannels(1);
    Mesh.ReserveNewVertices(B.Count);
    Mesh.ReserveNewVertexInstances(B.Count);
    Mesh.ReserveNewTriangles(B.NumIndices / 3);
    Mesh.ReserveNewEdges(B.NumIndices);
    FPolygonGroupID Group = Mesh.CreatePolygonGroup();
    const FName Slot(TEXT("Surface"));
    Attributes.GetPolygonGroupMaterialSlotNames()[Group] = Slot;
    TArray<FVertexInstanceID> VertexIds;
    VertexIds.Reserve(B.Count);
    for (int32 i = 0; i < B.Count; i++) {
        FVertexID id = Mesh.CreateVertex();
        VV[id] = Coordinates(B.XYZ + 3 * i, 100);
        FVertexInstanceID vi = Mesh.CreateVertexInstance(id);
        VertexIds.Add(vi);
        NN[vi] = Coordinates(B.N + 3 * i, 1).GetSafeNormal();
        TT[vi] = StableTangent(NN[vi]);
        SS[vi] = 1;
        UV.Set(vi, 0, FVector2f(B.UV[i * 2], 1.0f - B.UV[i * 2 + 1]));
        const FLinearColor c = FLinearColor::FromSRGBColor(B.getColor(i));
        CC[vi] = FVector4f(c.R, c.G, c.B, 1);
    }
    for (int32 j = 0; j + 2 < B.NumIndices; j += 3) {
        const uint32* q = &B.Index[j];
        if (q[0] == q[1] || q[1] == q[2] || q[0] == q[2])
            continue;
        FVertexInstanceID tri[]{VertexIds[q[0]], VertexIds[q[1]], VertexIds[q[2]]};
        Mesh.CreateTriangle(Group, MakeArrayView(tri));
    }
    UStaticMesh* S = Scene.Pin(NewObject<UStaticMesh>(GetTransientPackage(), NAME_None, RF_Transient));
    // Cooked builds do not run the editor's UV density pass. Runtime meshes
    // have a single texture channel whose tiling is authored in metres.
    auto& MeshSlot = S->GetStaticMaterials().Add_GetRef(FStaticMaterial(Surface, Slot));
    MeshSlot.UVChannelData = FMeshUVChannelInfo(100.0f);
    UStaticMesh::FBuildMeshDescriptionsParams Param;
    Param.bBuildSimpleCollision = false;
    Param.bCommitMeshDescription = false;
    Param.bMarkPackageDirty = false;
    Param.bFastBuild = true;
    Param.bUseHashAsGuid = false;
    TArray<const FMeshDescription*> Descriptions;
    Descriptions.Add(&Mesh);
    if (!S->BuildFromMeshDescriptions(Descriptions, Param))
        UE_LOG(LogTemp, Warning, TEXT("N219 static mesh build failed"));
    return S;
}

#include "FacadeChunks.inl"

void Procedural(FNLScene& Scene, const FBuffer& B, UMaterialInterface* Surface, const FString& Kind,
                bool bChunk, bool terrain) {
    UProceduralMeshComponent* Piece = NewObject<UProceduralMeshComponent>(Scene.Host);
    Piece->SetupAttachment(Scene.Host->GetRootComponent());
    Piece->SetCanEverAffectNavigation(false);
    Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    FProcMeshSection Section;
    Section.bEnableCollision = false;
    Section.ProcVertexBuffer.Reserve(B.Count);
    Section.ProcIndexBuffer.Append(B.Index, B.NumIndices);
    for (int32 j = 0; j < B.Count; ++j) {
        FProcMeshVertex v;
        v.Position = FVector(Coordinates(B.XYZ + 3 * j, 100));
        v.Normal = FVector(Coordinates(B.N + 3 * j, 1));
        v.Tangent = FProcMeshTangent(FVector(StableTangent(FVector3f(v.Normal))), false);
        v.UV0 = FVector2D(B.UV[j * 2], 1.0 - B.UV[j * 2 + 1]);
        v.Color = FLinearColor::FromSRGBColor(B.getColor(j)).ToFColor(false);
        Section.SectionLocalBox += v.Position;
        Section.ProcVertexBuffer.Add(v);
    }
    if (terrain && Kind == TEXT("glow") && !B.SolidPaint)
        Scene.Climate.InstallTower(Scene, Section, B.XYZ, B.RGBA);
    // Partition only the wing covering each playable interior. Static
    // buildings on the same tile and all campus landscaping stay visible.
    // Do this once on load, never rebuild terrain while walking indoors.
    if (terrain && Section.SectionLocalBox.Max.Z > 25.0 && Kind != TEXT("paint") && Kind != TEXT("distant")) {
        int32 section = 1;
        for (int site = 0; site < nl::teachingCount; ++site) {
            const auto& b = nl::teachingSite(site);
            const FVector pivot = FNLScene::World(b.center, 0.0);
            const double range = site == nl::mingde::index ? 6200.0 : (b.width + b.depth) * 52.0;
            if (pivot.X + range < Section.SectionLocalBox.Min.X ||
                pivot.X - range > Section.SectionLocalBox.Max.X ||
                pivot.Y + range < Section.SectionLocalBox.Min.Y ||
                pivot.Y - range > Section.SectionLocalBox.Max.Y)
                continue;
            const auto u = nl::right(b.yaw), v = u.cw();
            auto& indices = Section.ProcIndexBuffer;
            int32 out = 0;
            FProcMeshSection part;
            part.bEnableCollision = false;
            TMap<uint32, uint32> remap;
            for (int32 i = 0; i + 2 < indices.Num(); i += 3) {
                const auto& vertices = Section.ProcVertexBuffer;
                const FVector mid = (vertices[indices[i]].Position + vertices[indices[i + 1]].Position +
                                     vertices[indices[i + 2]].Position) /
                                    3.0;
                const nl::V delta = {0.01 * (mid.Y - pivot.Y), -0.01 * (mid.X - pivot.X)};
                const nl::V local = {delta.dot(u), delta.dot(v)};
                const bool inside = std::abs(local.x) <= b.width * 0.5 + 0.95 &&
                                    std::abs(local.z) <= b.depth * 0.5 + (Kind == TEXT("signboard") ? 4.2
                                                                          : site == 0               ? 1.679
                                                                                                    : 1.11);
                if (mid.Z > 18.0 && (inside || (site == nl::mingde::index && nl::mingde::facade(local)))) {
                    for (int j = 0; j < 3; ++j) {
                        const auto id = indices[i + j];
                        if (const uint32* exists = remap.Find(id))
                            part.ProcIndexBuffer.Add(*exists);
                        else {
                            const uint32 next = part.ProcVertexBuffer.Add(vertices[id]);
                            part.SectionLocalBox += vertices[id].Position;
                            remap.Add(id, next);
                            part.ProcIndexBuffer.Add(next);
                        }
                    }
                } else {
                    for (int j = 0; j < 3; ++j)
                        indices[out++] = indices[i + j];
                }
            }
            if (!part.ProcIndexBuffer.IsEmpty()) {
                indices.SetNum(out, EAllowShrinking::No);
                Piece->SetProcMeshSection(section, part);
                Piece->SetMaterial(section, Surface);
                Scene.Facades.Add(FNLFacade{Piece, site, section});
                ++section;
            }
        }
    }
    if (terrain && (Kind == TEXT("solid") || Kind == TEXT("metal")))
        DivideFacade(Scene, Section, Surface, Kind, bChunk);
    Piece->SetProcMeshSection(0, Section);
    Piece->SetCastShadow(Kind != TEXT("paint") && Kind != TEXT("glass") && Kind != TEXT("skylight") &&
                         Kind != TEXT("distant") && Kind != TEXT("glow") && Kind != TEXT("water") &&
                         Kind != TEXT("signboard"));
    Piece->SetMaterial(0, Surface);
    if (terrain && (Kind == TEXT("window") || Kind == TEXT("landmarkglass")))
        Scene.Climate.InstallWindows(Scene, Piece, Section);
    if (bChunk)
        Piece->SetCullDistance(Kind == TEXT("paint")       ? 50000.0f
                               : Kind == TEXT("signboard") ? 75000.0f
                                                           : 235000.0f);
    Piece->RegisterComponent();
    static const TSet<FString> breakable = {
        TEXT("solid"),       TEXT("metal"),     TEXT("window"),    TEXT("glass"),      TEXT("skylight"),
        TEXT("glow"),        TEXT("city"),      TEXT("dorm"),      TEXT("office"),     TEXT("college"),
        TEXT("streetscape"), TEXT("changwang"), TEXT("wenyuan"),   TEXT("zhongyuan"),  TEXT("qinyuan"),
        TEXT("cement"),      TEXT("signboard"), TEXT("metrohall"), TEXT("metrotiles"), TEXT("slabs"),
        TEXT("landmark"),    TEXT("landmarkglass")};
    if (terrain && breakable.Contains(Kind) &&
        (Piece->GetNumSections() > 1 || Section.SectionLocalBox.Max.Z > 24.0))
        Scene.FractureSources.Add({Piece, FName(*Kind)});
}

void SetupComponent(UPrimitiveComponent* C, USceneComponent* Parent) {
    C->SetupAttachment(Parent);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetCanEverAffectNavigation(false);
    C->SetGenerateOverlapEvents(false);
}

bool Editable(const FString& Name) {
    return Name == TEXT("coat") || Name == TEXT("jacket") || Name == TEXT("pants") || Name == TEXT("bag") ||
           Name == TEXT("hair") || Name == TEXT("skin") || Name == TEXT("shoes");
}
}

void FNLScene::ShowInterior(int Site) {
    if (Site == HiddenFacade)
        return;
    for (const auto& facade : Facades)
        if (facade.Site == Site || facade.Site == HiddenFacade) {
            facade.Part->SetMeshSectionVisible(facade.Section, facade.Site != Site);
        }
    HiddenFacade = Site;
}

UTexture2D* FNLScene::Texture(const FString& Name) {
    if (UTexture2D** Found = Textures.Find(Name))
        return *Found;
    FString Path = Directory / TEXT("art") / Name;
    if (!Path.EndsWith(TEXT(".png")) && !Path.EndsWith(TEXT(".jpg")))
        Path += TEXT(".jpg");
    FImage Img;
    if (!FImageUtils::LoadImage(*Path, Img)) {
        UE_LOG(LogTemp, Warning, TEXT("N219 missing texture %s"), *Name);
        Textures.Add(Name, nullptr);
        return nullptr;
    }
    if (Img.Format != ERawImageFormat::BGRA8 || Img.GammaSpace != EGammaSpace::sRGB)
        Img.ChangeFormat(ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    int W = Img.SizeX, H = Img.SizeY;
    UTexture2D* T = Pin(UTexture2D::CreateTransient(W, H, PF_B8G8R8A8));
    T->SRGB = true;
    T->NeverStream = true;
    T->Filter = TF_Trilinear;
    auto* PD = T->GetPlatformData();
    auto& Mips = PD->Mips;
    void* Raw = Mips[0].BulkData.Lock(LOCK_READ_WRITE);
    FMemory::Memcpy(Raw, Img.RawData.GetData(), W * H * 4);
    Mips[0].BulkData.Unlock();
    if (!Name.Contains(TEXT("LocalPhotos"))) {
        TArray64<uint8> Prev = MoveTemp(Img.RawData);
        while (W > 1 && H > 1) {
            int NW = FMath::Max(1, W / 2), NH = FMath::Max(1, H / 2);
            TArray64<uint8> Current;
            Current.SetNumUninitialized(NW * NH * 4);
            const uint8* A = Prev.GetData();
            for (int i = 0; i < NH; i++)
                for (int j = 0; j < NW; j++) {
                    int k = (i * 2 * W + j * 2) * 4, d = (i * NW + j) * 4;
                    for (int s = 0; s < 4; s++)
                        Current[d + s] =
                            uint8((A[k + s] + A[k + s + 4] + A[k + s + W * 4] + A[k + s + W * 4 + 4] + 2) >> 2);
                }
            FTexture2DMipMap* Mip = new FTexture2DMipMap();
            Mips.Add(Mip);
            Mip->SizeX = NW;
            Mip->SizeY = NH;
            Mip->SizeZ = 1;
            Mip->BulkData.Lock(LOCK_READ_WRITE);
            void* Bytes = Mip->BulkData.Realloc(NW * NH * 4);
            FMemory::Memcpy(Bytes, Current.GetData(), NW * NH * 4);
            Mip->BulkData.Unlock();
            Prev = MoveTemp(Current);
            W = NW;
            H = NH;
        }
    }
    T->UpdateResource();
    Textures.Add(Name, T);
    return T;
}

UMaterialInstanceDynamic* FNLScene::Material(const FString& Name, bool bOwn) {
    if (!bOwn)
        if (UMaterialInstanceDynamic** Found = Materials.Find(Name))
            return *Found;
    FString Style = TEXT("solid");
    if (Name == TEXT("branch") || Name == TEXT("plane"))
        Style = TEXT("foliage");
    if (Name == TEXT("glass") || Name == TEXT("sky") || Name == TEXT("soft") || Name == TEXT("water") ||
        Name == TEXT("ripple"))
        Style = Name;
    if (Name == TEXT("skylight"))
        Style = TEXT("glass");
    FString Path = FString::Printf(TEXT("/Game/Runtime/M_%s.M_%s"), *Style, *Style);
    UMaterialInterface* Parent = LoadObject<UMaterialInterface>(nullptr, *Path);
    if (!Parent) {
        UE_LOG(LogTemp, Error, TEXT("Missing material %s"), *Path);
        Parent = UMaterial::GetDefaultMaterial(MD_Surface);
    }
    UMaterialInstanceDynamic* Mat = Pin(UMaterialInstanceDynamic::Create(Parent, Host));
    static TSet<FString> Textured = {TEXT("asphalt"), TEXT("paving"),    TEXT("city"),        TEXT("office"),
                                     TEXT("tarmac"),  TEXT("grass"),     TEXT("meadow"),      TEXT("bark"),
                                     TEXT("dorm"),    TEXT("college"),   TEXT("streetscape"), TEXT("changwang"),
                                     TEXT("wenyuan"), TEXT("zhongyuan"), TEXT("qinyuan"),     TEXT("slabs"),
                                     TEXT("cement")};
    FString Diffuse;
    float Rough = 0.65f, Metal = 0, Emit = 0.01f, Spec = 0.35f;
    if (Textured.Contains(Name))
        Diffuse = Name;
    if (Name == TEXT("metal")) {
        Rough = 0.29f;
        Metal = 0.62f;
    }
    if (Name == TEXT("features")) {
        Rough = 0.84f;
        Spec = 0.13f;
        Emit = 0.055f;
    }
    if (Name == TEXT("portraitskin")) {
        Rough = 0.79f;
        Spec = 0.21f;
        Emit = 0.076f;
    }
    if (Name == TEXT("landmark") || Name == TEXT("landmarkglass"))
        Diffuse = TEXT("landmark");
    if (Name == TEXT("landmarkglass")) {
        Rough = 0.23f;
        Metal = 0.22f;
        Spec = 0.67f;
        Emit = 0.062f;
    }
    if (Name == TEXT("window")) {
        Rough = 0.15f;
        Metal = 0.37f;
        Spec = 0.79f;
        Emit = 0.074f;
    }
    if (Name == TEXT("coat")) {
        Rough = 0.235f;
        Metal = 0.41f;
        Spec = 0.72f;
    }
    if (Name == TEXT("glass")) {
        Rough = 0.145f;
        Spec = 0.81f;
        Mat->SetScalarParameterValue(TEXT("Alpha"), 0.235f);
    }
    if (Name == TEXT("skylight")) {
        Rough = 0.58f;
        Spec = 0.18f;
        Emit = 0.93f;
        Mat->SetScalarParameterValue(TEXT("Alpha"), 0.91f);
    }
    if (Name == TEXT("sky")) {
        Diffuse = TEXT("day");
        Mat->SetTextureParameterValue(TEXT("DuskMap"), Texture(TEXT("sunset")));
    }
    if (Name == TEXT("grass")) {
        Rough = 0.91f;
        Spec = 0.12f;
    }
    if (Name == TEXT("rubber")) {
        Diffuse = TEXT("cement");
        Rough = 0.92f;
    }
    if (Name == TEXT("water")) {
        Rough = 0.243f;
        Metal = 0.21f;
        Spec = 0.68f;
        Diffuse = TEXT("cement");
        Emit = 0.18f;
    }
    if (Name == TEXT("ripple"))
        Emit = 0.74f;
    if (Name == TEXT("branch") || Name == TEXT("plane")) {
        Diffuse = Name + TEXT(".png");
        Rough = 0.94f;
        Spec = 0.073f;
        Emit = 0.145f;
    }
    if (Name == TEXT("signboard")) {
        Diffuse = Name + TEXT(".png");
        Emit = 0.46f;
        Rough = 0.45f;
    }
    if (Name == TEXT("glow") || Name == TEXT("headlight") || Name == TEXT("light") || Name == TEXT("brake"))
        Emit = 0.32f;
    if (!Diffuse.IsEmpty())
        Mat->SetTextureParameterValue(TEXT("Pattern"), Texture(Diffuse));
    Mat->SetScalarParameterValue(TEXT("Emit"), Emit);
    Mat->SetScalarParameterValue(TEXT("Metal"), Metal);
    Mat->SetScalarParameterValue(TEXT("Roughness"), Rough);
    Mat->SetScalarParameterValue(TEXT("Specular"), Spec);
    if (Name == TEXT("glow"))
        Glow = Mat;
    if (!bOwn)
        Materials.Add(Name, Mat);
    return Mat;
}

bool FNLScene::Pack(const FString& Name, bool bFixed) {
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes, *(Directory / TEXT("assets") / (Name + TEXT(".bin")))) ||
        Bytes.Num() < 12 || FMemory::Memcmp(Bytes.GetData(), "N219", 4))
        return false;
    int32 Len;
    FMemory::Memcpy(&Len, Bytes.GetData() + 4, 4);
    if (Len <= 0 || Len > Bytes.Num() - 8 || (Len % 4))
        return false;
    FUTF8ToTCHAR Chars(reinterpret_cast<const ANSICHAR*>(Bytes.GetData() + 8), Len);
    FString Text(Chars.Length(), Chars.Get());
    FObj Index;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Index) || !Index.IsValid())
        return false;
    const FObj& Instances = Index->GetObjectField(TEXT("instances"));
    const FObj& Pivots = Index->GetObjectField(TEXT("pivots"));
    const uint8* Data = Bytes.GetData() + 8 + Len;
    int64 MaxBytes = Bytes.Num() - 8 - Len;
    const auto& All = Index->GetArrayField(TEXT("batches"));
    for (const auto& Item : All) {
        const auto& D = Item->AsObject();
        FString Kind = D->GetStringField(TEXT("mat")), Paint = D->GetStringField(TEXT("paint"));
        const FString Group = D->GetStringField(TEXT("group")), Tile = D->GetStringField(TEXT("tile"));
        int32 LOD = (int32)D->GetNumberField(TEXT("lod"));
        int64 Offset = (int64)D->GetNumberField(TEXT("offset"));
        FBuffer B;
        B.Count = (int)D->GetNumberField(TEXT("count"));
        B.NumIndices = (int)D->GetNumberField(TEXT("numIdx"));
        if (Offset < 0 || B.Count <= 0 || B.NumIndices <= 0 ||
            Offset + int64(B.Count) * 36 + int64(B.NumIndices) * 4 > MaxBytes)
            return false;
        B.XYZ = (const float*)(Data + Offset);
        B.N = B.XYZ + 3 * B.Count;
        B.UV = B.N + 3 * B.Count;
        B.RGBA = (const uint8*)(B.UV + 2 * B.Count);
        B.Index = (const uint32*)(B.RGBA + B.Count * 4);
        for (int32 k = 0; k < B.NumIndices; k++)
            if (B.Index[k] >= uint32(B.Count))
                return false;
        B.SolidPaint = Editable(Paint);
        nl::portrait::Mesh refined;
        if (!bFixed && Group == TEXT("head") && (Name == TEXT("male") || Name == TEXT("female"))) {
            auto& art = Models.FindOrAdd(Name).Portrait;
            if (!art)
                art = MakeShared<nl::portrait::Portrait>(Name == TEXT("female"));
            bool replace = false;
            if (Paint == TEXT("skin"))
                replace = art->skin(B.XYZ, B.N, B.Index, B.Count, B.NumIndices, refined);
            else if (Paint.IsEmpty() && art->bind(B.XYZ, B.N, B.RGBA, B.Index, B.Count, B.NumIndices)) {
                art->animate({}, refined);
                Kind = TEXT("features");
                replace = true;
            }
            if (replace) {
                B.XYZ = refined.xyz.data();
                B.N = refined.norm.data();
                B.RGBA = refined.rgba.data();
                B.SolidPaint = false;
            }
        }
        if (Paint == TEXT("coat"))
            Kind = Paint;
        nl::ride::Lenses Lights;
        const bool Bus = Name == TEXT("bus");
        if (!bFixed && Group == TEXT("body") &&
            ((Bus && Paint == TEXT("metal")) || (Name == TEXT("car") && Paint.IsEmpty())) &&
            Lights.split(Bus, B.XYZ, B.RGBA, B.Index, B.NumIndices)) {
            const auto Range = std::minmax_element(Lights.lit.begin(), Lights.lit.end());
            const uint32 First = *Range.first, Last = *Range.second;
            for (auto& V : Lights.lit)
                V -= First;
            FBuffer Lens = B;
            Lens.Count = int(Last - First + 1);
            Lens.XYZ += 3 * First;
            Lens.N += 3 * First;
            Lens.UV += 2 * First;
            Lens.RGBA += 4 * First;
            Lens.Index = Lights.lit.data();
            Lens.NumIndices = int(Lights.lit.size());
            FNLPart Part;
            Part.Group = Group;
            Part.Kind = TEXT("light");
            Part.Paint = TEXT("reverse");
            Part.Mesh = MakeMesh(*this, Lens, Material(Part.Kind));
            Models.FindOrAdd(Name).Parts.Add(MoveTemp(Part));
            B.Index = Lights.rest.data();
            B.NumIndices = int(Lights.rest.size());
        }
        auto* Surface = Material(Kind);
        if (bFixed && Group == TEXT("world")) {
            Procedural(*this, B, Surface, Kind, !Tile.IsEmpty(),
                       (Name == TEXT("terrain") || Name == TEXT("boards")));
            continue;
        }
        if (bFixed && !Instances->HasField(Group))
            continue;
        UStaticMesh* Mesh = MakeMesh(*this, B, Surface);
        if (bFixed) {
            auto* C = NewObject<UInstancedStaticMeshComponent>(Host);
            SetupComponent(C, Host->GetRootComponent());
            C->SetStaticMesh(Mesh);
            C->SetMaterial(0, Surface);
            bool Trees = Group.StartsWith(TEXT("plane")) || Group == TEXT("osmanthus");
            float Cut = Trees                          ? (LOD ? 122000.0f : 24500.0f)
                        : Group == TEXT("shrub")       ? 24000.0f
                        : Group == TEXT("lamp")        ? 55000.0f
                        : Group.StartsWith(TEXT("s8")) ? 147000.0f
                                                       : 36500.0f;
            // Near-field parked props reuse the full playable meshes. Keep
            // the detailed rows local to the square, outside distant views.
            if (Group.StartsWith(TEXT("parkCycle")))
                Cut = 11200.0f;
            if (Group.StartsWith(TEXT("parkSaloon")))
                Cut = 16800.0f;
            C->SetCullDistances((int32)(Cut * 0.9f), (int32)Cut);
            C->SetCastShadow(!LOD && Kind != TEXT("glow") && Kind != TEXT("glass"));
            if (Trees) {
                if (LOD) {
                    FarTrees.Add(C);
                    C->InstanceMinDrawDistance = 20400;
                } else
                    NearTrees.Add(C);
            }
            const auto& Entries = Instances->GetArrayField(Group);
            TArray<FTransform> Tr;
            Tr.Reserve(Entries.Num());
            for (const auto& E : Entries) {
                const auto& V = E->AsArray();
                FVector P = PointFrom(V);
                double A = V[3]->AsNumber();
                FTransform T(FRotator(0, FMath::RadiansToDegrees(A), 0), P,
                             FVector(V[6]->AsNumber(), V[4]->AsNumber(), V[5]->AsNumber()));
                Tr.Add(T);
                if (Group == TEXT("lamp") && Kind == TEXT("glow"))
                    LampPoints.Add(T.TransformPosition(FVector(0, 193, 735)));
            }
            C->AddInstances(Tr, false, false, false);
            C->RegisterComponent();
        } else {
            FNLPart Part;
            Part.Group = Group;
            Part.Kind = Kind;
            Part.Paint = Paint;
            Part.Mesh = Mesh;
            if (Group == TEXT("body") &&
                ((Bus && Paint.IsEmpty()) ||
                 (Name == TEXT("car") && (Paint.IsEmpty() || Paint == TEXT("coat"))))) {
                nl::itemart::Mesh Cab;
                Cab.xyz.assign(B.XYZ, B.XYZ + 3 * B.Count);
                Cab.norm.assign(B.N, B.N + 3 * B.Count);
                Cab.uv.assign(B.UV, B.UV + 2 * B.Count);
                Cab.color.assign(B.RGBA, B.RGBA + 4 * B.Count);
                Cab.index.assign(B.Index, B.Index + B.NumIndices);
                if (nl::ride::openCabin(Cab, Bus, !Paint.IsEmpty())) {
                    FBuffer Driven = B;
                    Driven.XYZ = Cab.xyz.data();
                    Driven.N = Cab.norm.data();
                    Driven.UV = Cab.uv.data();
                    Driven.RGBA = Cab.color.data();
                    Driven.Index = Cab.index.data();
                    Driven.Count = int(Cab.count());
                    Driven.NumIndices = int(Cab.index.size());
                    Part.Cabin = MakeMesh(*this, Driven, Surface);
                }
            }
            if ((Name == TEXT("male") || Name == TEXT("female")) && Group == TEXT("foreArmR") &&
                Paint == TEXT("skin")) {
                std::vector<float> shape, norm;
                if (nl::avatar::photoHand(B.XYZ, B.N, B.Count, B.NumIndices, Name == TEXT("female"), shape,
                                          norm)) {
                    FBuffer hand = B;
                    hand.XYZ = shape.data();
                    hand.N = norm.data();
                    Part.PhotoHand = MakeMesh(*this, hand, Surface);
                }
            }
            if (Pivots->HasField(Group))
                Part.Pivot = PointFrom(Pivots->GetArrayField(Group));
            Models.FindOrAdd(Name).Parts.Add(MoveTemp(Part));
        }
    }
    UE_LOG(LogTemp, Display, TEXT("N219 loaded %s %d batches"), *Name, All.Num());
    return true;
}

bool FNLScene::Load(UWorld* W, nl::City& City) {
    this->Directory = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Campus"));
    bSilent = FParse::Param(FCommandLine::Get(), TEXT("NoSound"));
    Host = W->SpawnActor<AActor>();
    if (!Host)
        return false;
    auto* Root = NewObject<USceneComponent>(Host, TEXT("CampusOrigin"));
    Host->SetRootComponent(Root);
    Root->RegisterComponent();
    TArray<uint8> Routes;
    if (!FFileHelper::LoadFileToArray(Routes, *(Directory / TEXT("assets/routes.dat"))) ||
        !City.load(Routes.GetData(), Routes.Num()) || City.stations.size() < 2)
        return false;
    if (!Pack(TEXT("terrain"), true) || !Pack(TEXT("transit"), true) || !Pack(TEXT("boards"), true))
        return false;
    for (const TCHAR* Name :
         {TEXT("male"), TEXT("female"), TEXT("car"), TEXT("bus"), TEXT("bike"), TEXT("metro")})
        if (!Pack(Name, false))
            return false;
    BuildAccess(City);
    return true;
}

#include "AccessMeshes.inl"
#include "AccessParking.inl"
#include "CampusCarry.inl"
#include "CampusBusLook.inl"
