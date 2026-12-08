using UnrealBuildTool;
using System.Collections.Generic;

public class venue4d_unrealEditorTarget : TargetRules
{
	public venue4d_unrealEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("venue4d_unreal");
	}
}
