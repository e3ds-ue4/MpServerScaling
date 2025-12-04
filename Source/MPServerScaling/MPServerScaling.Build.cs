// Copyright Eagle 3D Streaming All Rights Reserved.

using UnrealBuildTool;

public class MPServerScaling : ModuleRules
{
	public MPServerScaling(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"HTTP",
			"Json",
			"JsonUtilities"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Projects",
			"EngineSettings"
		});
	}
}