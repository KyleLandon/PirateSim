using UnrealBuildTool;

public class PirateSimTarget : TargetRules
{
	public PirateSimTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.AddRange(new string[] { "Marine", "PirateSim" });
	}
}
