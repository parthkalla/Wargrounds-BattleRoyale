using UnrealBuildTool;

public class SSKEditor : ModuleRules
{
	public SSKEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		
		PublicDefinitions.Add("SSKEditor_API=DLLEXPORT");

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
				"SteamSubsystemKit",
			}
		);
	}
}

