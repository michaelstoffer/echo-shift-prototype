// Copyright (c) 2026 Michael Stoffer. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "EchoShiftHUD.generated.h"

/** Draws an aiming dot that grows and turns yellow over an object that can be grabbed. */
UCLASS()
class ECHOSHIFT_API AEchoShiftHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
