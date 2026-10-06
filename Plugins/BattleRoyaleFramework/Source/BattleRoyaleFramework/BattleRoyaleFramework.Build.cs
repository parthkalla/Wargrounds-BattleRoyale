using UnrealBuildTool;

public class BattleRoyaleFramework : ModuleRules
{
	public BattleRoyaleFramework(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		bUseUnity = false;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"NetCore",
			"GameplayTags",
			"UMG",
			"InputCore",
			"EnhancedInput",
			"AnimGraphRuntime",
			"MotionWarping",
			"ChaosVehicles",
			"PhysicsCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore",
			"RenderCore",
			"MeshDescription",
			"StaticMeshDescription",
			"IKRig",
			"AnimationCore",
			"ImageWrapper",
			"Niagara",
			"AIModule",
			"MoviePlayer",
			"AudioMixer",
			"ProceduralMeshComponent",
			"OnlineSubsystem",
			"OnlineSubsystemUtils"
		});
	}
}
