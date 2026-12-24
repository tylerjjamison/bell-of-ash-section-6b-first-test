using UnrealBuildTool;

public class BellOfAshEvolution : ModuleRules
{
	public BellOfAshEvolution(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Projects", "ProceduralMeshComponent" });
	}
}
