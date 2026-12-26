using UnrealBuildTool;

public class PirateSimEditorTarget : TargetRules
{
	public PirateSimEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.AddRange(new string[] { "Marine", "PirateSim" });
	}
}
