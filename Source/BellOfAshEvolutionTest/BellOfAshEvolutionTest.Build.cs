using UnrealBuildTool;

public class BellOfAshEvolutionTest : ModuleRules
{
	public BellOfAshEvolutionTest(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
	}
}
