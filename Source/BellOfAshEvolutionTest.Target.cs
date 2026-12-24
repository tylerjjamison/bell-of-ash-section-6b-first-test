using UnrealBuildTool;

public class BellOfAshEvolutionTestTarget : TargetRules
{
	public BellOfAshEvolutionTestTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("BellOfAshEvolutionTest");
	}
}
