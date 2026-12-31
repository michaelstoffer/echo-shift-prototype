// Copyright (c) 2026 Michael Stoffer. All rights reserved.

using UnrealBuildTool;

public class EchoShiftTarget : TargetRules
{
	public EchoShiftTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("EchoShift");
	}
}
