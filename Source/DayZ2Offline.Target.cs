using UnrealBuildTool;

public class DayZ2OfflineTarget : TargetRules
{
    public DayZ2OfflineTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("DayZ2Offline");
    }
}
