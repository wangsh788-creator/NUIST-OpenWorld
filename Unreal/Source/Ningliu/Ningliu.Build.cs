using UnrealBuildTool;
using System.IO;

public class Ningliu : ModuleRules {
    public Ningliu(ReadOnlyTargetRules Target) : base(Target) {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        PublicDependencyModuleNames.AddRange(
            new[] { "Core", "CoreUObject", "Engine", "InputCore", "Json", "ImageWrapper", "ImageCore",
                    "AudioMixer", "RenderCore", "RHI", "Slate", "SlateCore", "ApplicationCore", "UMG",
                    "ProceduralMeshComponent", "MeshDescription", "StaticMeshDescription" });
        if (Target.bBuildEditor)
            PrivateDependencyModuleNames.AddRange(new[] { "UnrealEd", "AssetRegistry" });
    }
}
