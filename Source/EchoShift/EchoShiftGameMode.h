// Copyright (c) 2026 Michael Stoffer. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EchoShiftGameMode.generated.h"

/** Spawns the player as AEchoShiftCharacter and shows the aiming dot. */
UCLASS()
class ECHOSHIFT_API AEchoShiftGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AEchoShiftGameMode();
};
