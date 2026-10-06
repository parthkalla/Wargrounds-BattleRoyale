using UnrealBuildTool;

public class ModularTPSFramework : ModuleRules
{
    public ModularTPSFramework(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new[]
            {
                "Core",
                "CoreUObject",
                "Engine",
                "InputCore",
                "GameplayTags",
                "PhysicsCore"
            });

        PrivateDependencyModuleNames.AddRange(
            new[]
            {
                "Niagara"
            });
    }
}
