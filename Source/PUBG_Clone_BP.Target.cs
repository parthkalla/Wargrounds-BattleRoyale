using UnrealBuildTool;
using System.Collections.Generic;

public class PUBG_Clone_BPTarget : TargetRules
{
	public PUBG_Clone_BPTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("DEFINITIVEFPSKIT");
	}
}
