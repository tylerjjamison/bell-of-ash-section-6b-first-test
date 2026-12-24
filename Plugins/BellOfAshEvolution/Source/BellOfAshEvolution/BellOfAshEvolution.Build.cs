using System.IO;
using UnrealBuildTool;

public class BellOfAshEvolution : ModuleRules
{
	public BellOfAshEvolution(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Projects", "ProceduralMeshComponent" });

		// The number tables are plain files, so a packaged game only has them if they are listed here
		foreach (string Table in Directory.GetFiles(Path.Combine(PluginDirectory, "Data"), "*.csv"))
		{
			RuntimeDependencies.Add(Table, StagedFileType.UFS);
		}
	}
}
