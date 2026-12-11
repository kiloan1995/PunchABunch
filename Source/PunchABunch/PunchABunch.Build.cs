// Copyright Punch A Bunch.

using UnrealBuildTool;

public class PunchABunch : ModuleRules
{
	public PunchABunch(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
			"DeveloperSettings", "NetCore",
			"UMG", "Slate", "SlateCore", "RenderCore", "RHI", "MovieScene", "MovieSceneTracks",
			"OnlineSubsystem", "OnlineSubsystemUtils", "Sockets", "EngineSettings"
		});
	}
}
