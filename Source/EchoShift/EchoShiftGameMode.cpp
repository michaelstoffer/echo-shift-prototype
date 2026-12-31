// Copyright (c) 2026 Michael Stoffer. All rights reserved.

#include "EchoShiftGameMode.h"

#include "EchoShiftCharacter.h"
#include "EchoShiftHUD.h"

AEchoShiftGameMode::AEchoShiftGameMode()
{
	DefaultPawnClass = AEchoShiftCharacter::StaticClass();
	HUDClass = AEchoShiftHUD::StaticClass();
}
