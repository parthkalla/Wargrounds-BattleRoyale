using UnrealBuildTool;
using System.Collections.Generic;

public class PUBG_Clone_BPEditorTarget : TargetRules
{
	public PUBG_Clone_BPEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("DEFINITIVEFPSKIT");
	}
}
