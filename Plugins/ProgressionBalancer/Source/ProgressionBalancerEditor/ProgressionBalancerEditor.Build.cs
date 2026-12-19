using UnrealBuildTool;

public class ProgressionBalancerEditor : ModuleRules
{
    public ProgressionBalancerEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "Slate",
            "SlateCore",
            "UnrealEd",
            "PropertyEditor",
            "AssetRegistry",
            "WorkspaceMenuStructure"
        });
    }
}
