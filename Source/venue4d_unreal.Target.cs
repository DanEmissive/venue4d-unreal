using UnrealBuildTool;
using System.Collections.Generic;

public class venue4d_unrealTarget : TargetRules
{
	public venue4d_unrealTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("venue4d_unreal");
	}
}
