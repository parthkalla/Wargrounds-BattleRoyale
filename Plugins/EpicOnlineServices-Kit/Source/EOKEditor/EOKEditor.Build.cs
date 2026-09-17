using UnrealBuildTool;

public class EOKEditor : ModuleRules
{
    public EOKEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
        
        PublicDefinitions.Add("EOKEditor_API=DLLEXPORT");

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core", "MainFrame", "EditorStyle",
            }
        );
        
        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "CoreUObject",
                "Engine",
                "Slate",
                "SlateCore",
                "EditorStyle",
                "UnrealEd",
                "LevelEditor",
                "ToolMenus",
                "Projects",
                "UnrealEd", 
                "LauncherServices",
                "EpicOnlineServicesKitV2",
            }
        );
    }
}