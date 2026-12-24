using UnrealBuildTool;

public class BellOfAshEvolutionTestEditorTarget : TargetRules
{
	public BellOfAshEvolutionTestEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("BellOfAshEvolutionTest");
	}
}
