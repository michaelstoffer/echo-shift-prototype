// Copyright (c) 2026 Michael Stoffer. All rights reserved.

#include "EchoShiftHUD.h"

#include "Engine/Canvas.h"
#include "GameFramework/Pawn.h"
#include "GrabComponent.h"

void AEchoShiftHUD::DrawHUD()
{
	Super::DrawHUD();

	const APawn* ViewedPawn = GetOwningPawn();
	const UGrabComponent* Grabber = ViewedPawn ? ViewedPawn->FindComponentByClass<UGrabComponent>() : nullptr;
	if (!Canvas || !Grabber || Grabber->IsHolding())
	{
		return;
	}

	// Size changes as well as color, so the cue does not rely on color vision.
	const bool bHasTarget = Grabber->FindTarget() != nullptr;
	const float Size = bHasTarget ? 12.0f : 5.0f;
	const FLinearColor Color = bHasTarget ? FLinearColor::Yellow : FLinearColor::White;
	DrawRect(Color, (Canvas->ClipX - Size) * 0.5f, (Canvas->ClipY - Size) * 0.5f, Size, Size);
}
