using UnrealBuildTool;

public class MTPSCombat : ModuleRules
{
	public MTPSCombat(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"NetCore"
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"Projects"
			}
		);

		// Optional: Orbit binding can call into ModularTPSFramework if present.
		// If you remove ModularTPSFramework plugin, also remove this dependency and the include in MTPSCombatCameraOrbitBindingComponent.cpp.
		PrivateDependencyModuleNames.Add("ModularTPSFramework");
	}
}

