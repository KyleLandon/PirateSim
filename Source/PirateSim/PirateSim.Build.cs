using UnrealBuildTool;

public class PirateSim : ModuleRules
{
	public PirateSim(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "NetCore",
			"ProceduralMeshComponent", "Marine"
		});
	}
}
