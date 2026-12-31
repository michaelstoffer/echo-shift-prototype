// Copyright (c) 2026 Michael Stoffer. All rights reserved.

using UnrealBuildTool;

public class EchoShift : ModuleRules
{
	public EchoShift(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Lets files in subfolders such as Tests include module headers by name.
		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
		PrivateDependencyModuleNames.AddRange(new string[] { "InputCore", "EnhancedInput" });
	}
}
