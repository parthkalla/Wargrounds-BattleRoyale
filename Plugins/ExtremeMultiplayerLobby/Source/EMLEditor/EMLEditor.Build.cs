using UnrealBuildTool;

public class EMLEditor : ModuleRules
{
	public EMLEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		
		PublicDefinitions.Add("EMLEditor_API=DLLEXPORT");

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
				"ExtremeMultiplayerLobby",
				"Slate",
				"SlateCore",
			}
		);
	}
}

