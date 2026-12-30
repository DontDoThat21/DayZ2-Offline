using UnrealBuildTool;

public class DayZ2OfflineEditorTarget : TargetRules
{
    public DayZ2OfflineEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("DayZ2Offline");
    }
}
