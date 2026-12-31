// Copyright (c) 2026 Michael Stoffer. All rights reserved.

using UnrealBuildTool;

public class EchoShiftEditorTarget : TargetRules
{
	public EchoShiftEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("EchoShift");
	}
}
