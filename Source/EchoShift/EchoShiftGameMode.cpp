// Copyright (c) 2026 Michael Stoffer. All rights reserved.

#include "EchoShiftGameMode.h"

#include "EchoShiftCharacter.h"

AEchoShiftGameMode::AEchoShiftGameMode()
{
	DefaultPawnClass = AEchoShiftCharacter::StaticClass();
}
