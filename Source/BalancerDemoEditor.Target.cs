using UnrealBuildTool;
using System.Collections.Generic;

public class BalancerDemoEditorTarget : TargetRules
{
    public BalancerDemoEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("BalancerDemo");
    }
}
