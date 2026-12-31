// Copyright (c) 2026 Michael Stoffer. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "EchoShiftHUD.generated.h"

/** Draws an aiming dot, and the predicted path and charge bar while a throw is charging. */
UCLASS()
class ECHOSHIFT_API AEchoShiftHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	/** Draws a square centered on a screen position, with a dark edge so it shows on bright scenes. */
	void DrawDot(float CenterX, float CenterY, float Size, const FLinearColor& Color);
};
