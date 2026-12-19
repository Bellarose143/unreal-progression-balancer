using UnrealBuildTool;
using System.Collections.Generic;

public class BalancerDemoTarget : TargetRules
{
    public BalancerDemoTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("BalancerDemo");
    }
}
