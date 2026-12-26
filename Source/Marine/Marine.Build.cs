using UnrealBuildTool;

// Pure C++ sailing physics with no Unreal types, so it can be tested in seconds.
public class Marine : ModuleRules
{
	public Marine(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.NoPCHs;
		bUseUnity = false;
		PublicDependencyModuleNames.Add("Core");
	}
}
