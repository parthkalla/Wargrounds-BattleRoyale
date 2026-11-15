using UnrealBuildTool;

public class FPSCompetitiveRules : ModuleRules
{
	public FPSCompetitiveRules(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"NetCore"
		});
	}
}
