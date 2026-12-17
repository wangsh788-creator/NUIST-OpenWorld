using UnrealBuildTool;

public class NingliuEditorTarget : TargetRules {
    public NingliuEditorTarget(TargetInfo Target) : base(Target) {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Ningliu");
    }
}
