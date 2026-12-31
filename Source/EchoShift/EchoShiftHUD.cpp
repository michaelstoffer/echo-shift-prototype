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
	if (!Canvas || !Grabber)
	{
		return;
	}

	const float CenterX = Canvas->ClipX * 0.5f;
	const float CenterY = Canvas->ClipY * 0.5f;
	if (!Grabber->IsHolding())
	{
		// Size changes as well as color, so the cue does not rely on color vision.
		const bool bHasTarget = Grabber->FindTarget() != nullptr;
		DrawDot(CenterX, CenterY, bHasTarget ? 12.0f : 5.0f, bHasTarget ? FLinearColor::Yellow : FLinearColor::White);
		return;
	}

	DrawDot(CenterX, CenterY, 5.0f, FLinearColor::White);
	if (!Grabber->IsCharging())
	{
		return;
	}

	const TArray<FVector> Path = Grabber->PredictThrow();
	for (int32 Index = 1; Index < Path.Num(); ++Index)
	{
		const FVector ScreenPoint = Project(Path[Index]);
		if (ScreenPoint.Z > 0.0)
		{
			const bool bIsLanding = Index == Path.Num() - 1;
			DrawDot(ScreenPoint.X, ScreenPoint.Y, bIsLanding ? 14.0f : 5.0f,
					bIsLanding ? FLinearColor::Yellow : FLinearColor::White);
		}
	}

	constexpr float BarWidth = 120.0f;
	constexpr float BarHeight = 8.0f;
	const float BarX = CenterX - BarWidth * 0.5f;
	const float BarY = CenterY + 40.0f;
	DrawRect(FLinearColor::Black, BarX - 2.0f, BarY - 2.0f, BarWidth + 4.0f, BarHeight + 4.0f);
	DrawRect(FLinearColor::Yellow, BarX, BarY, BarWidth * Grabber->GetCharge(), BarHeight);
}

void AEchoShiftHUD::DrawDot(const float CenterX, const float CenterY, const float Size, const FLinearColor& Color)
{
	const float Outer = Size + 2.0f;
	DrawRect(FLinearColor::Black, CenterX - Outer * 0.5f, CenterY - Outer * 0.5f, Outer, Outer);
	DrawRect(Color, CenterX - Size * 0.5f, CenterY - Size * 0.5f, Size, Size);
}
