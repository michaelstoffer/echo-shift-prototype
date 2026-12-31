// Copyright (c) 2026 Michael Stoffer. All rights reserved.

#include "GrabComponent.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/GameplayStaticsTypes.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"

namespace
{
// Keeps a held object off the floor and out from above the character's head.
constexpr float MinHoldPitch = -45.0f;
constexpr float MaxHoldPitch = 60.0f;

// Holds the object toward the camera's side, so the body does not hide it.
constexpr float HoldSideOffset = 40.0f;

// How far ahead to look for the point under the aiming dot, in cm.
constexpr float ThrowAimRange = 5000.0f;
} // namespace

UGrabComponent::UGrabComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UGrabComponent::BeginPlay()
{
	Super::BeginPlay();

	PhysicsHandle = NewObject<UPhysicsHandleComponent>(GetOwner(), TEXT("GrabPhysicsHandle"));
	PhysicsHandle->RegisterComponent();
}

void UGrabComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Drop();
	RestoreCollision();
	Super::EndPlay(EndPlayReason);
}

void UGrabComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!IsHolding())
	{
		// Restoring collision while overlapping would launch the character or the object.
		if (ModifiedObject.IsValid() && IsClearOfOwner(ModifiedObject.Get()))
		{
			RestoreCollision();
		}
		return;
	}

	const UPrimitiveComponent* Held = PhysicsHandle->GetGrabbedComponent();
	FVector ViewLocation;
	FRotator ViewRotation;
	if (!Held->IsSimulatingPhysics() || !GetView(ViewLocation, ViewRotation))
	{
		Drop();
		return;
	}

	const float Pitch = FMath::Clamp(FRotator::NormalizeAxis(ViewRotation.Pitch), MinHoldPitch, MaxHoldPitch);
	const FRotator HoldRotation(Pitch, ViewRotation.Yaw, 0.0f);
	const FRotator YawRotation(0.0f, ViewRotation.Yaw, 0.0f);
	const FVector Side = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y) * HoldSideOffset;
	const FVector HoldPoint =
		GetOwner()->GetActorLocation() + Side + HoldRotation.Vector() * (HoldDistance + HeldRadius);

	PhysicsHandle->SetTargetLocationAndRotation(HoldPoint, (YawRotation.Quaternion() * HeldRotation).Rotator());

	if (UpdateStretch(FVector::Dist(Held->GetCenterOfMass(), HoldPoint), DeltaTime))
	{
		Drop();
		return;
	}

	if (bCharging)
	{
		ChargeTime += DeltaTime;
	}
}

void UGrabComponent::ToggleGrab()
{
	if (IsHolding())
	{
		Drop();
	}
	else if (UPrimitiveComponent* Target = FindTarget())
	{
		Grab(Target);
	}
}

void UGrabComponent::Grab(UPrimitiveComponent* Target)
{
	FVector ViewLocation;
	FRotator ViewRotation;
	if (!PhysicsHandle || !GetView(ViewLocation, ViewRotation))
	{
		return;
	}

	// Covers grabbing again before the last object was clear of the character.
	RestoreCollision();

	ModifiedObject = Target;
	SavedPawnResponse = Target->GetCollisionResponseToChannel(ECC_Pawn);
	SavedCameraResponse = Target->GetCollisionResponseToChannel(ECC_Camera);
	bSavedGravity = Target->IsGravityEnabled();

	// The held object must not push the character or make the camera boom shorten.
	Target->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Target->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Target->SetEnableGravity(false);

	const FQuat ViewYaw = FRotator(0.0f, ViewRotation.Yaw, 0.0f).Quaternion();
	HeldRotation = ViewYaw.Inverse() * Target->GetComponentQuat();
	HeldRadius = Target->Bounds.SphereRadius;
	StretchTime = 0.0f;

	PhysicsHandle->SetInterpolationSpeed(GetFollowSpeed(Target->GetMass()));
	PhysicsHandle->GrabComponentAtLocationWithRotation(Target, NAME_None, Target->GetCenterOfMass(),
													   Target->GetComponentRotation());
	Target->WakeAllRigidBodies();
}

void UGrabComponent::Drop()
{
	bCharging = false;
	ChargeTime = 0.0f;
	if (!IsHolding())
	{
		return;
	}

	UPrimitiveComponent* Held = PhysicsHandle->GetGrabbedComponent();
	PhysicsHandle->ReleaseComponent();
	Held->SetEnableGravity(bSavedGravity);
	Held->WakeAllRigidBodies();
}

void UGrabComponent::StartCharge()
{
	if (IsHolding())
	{
		bCharging = true;
		ChargeTime = 0.0f;
	}
}

void UGrabComponent::ReleaseCharge()
{
	if (!bCharging || !IsHolding())
	{
		return;
	}

	// Dropping clears the charge and the held object, so read both first.
	UPrimitiveComponent* Thrown = PhysicsHandle->GetGrabbedComponent();
	const FVector ThrowVelocity = GetThrowVelocity();
	Drop();
	Thrown->SetPhysicsLinearVelocity(ThrowVelocity);
	Thrown->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
}

float UGrabComponent::GetCharge() const
{
	return ChargeDuration > 0.0f ? FMath::Clamp(ChargeTime / ChargeDuration, 0.0f, 1.0f) : 1.0f;
}

float UGrabComponent::GetThrowSpeed(const float Charge, const float Mass) const
{
	const float Weight = MaxCarryMass > 0.0f ? FMath::Clamp(Mass / MaxCarryMass, 0.0f, 1.0f) : 1.0f;
	const float LightSpeed = FMath::Lerp(MinThrowSpeed, MaxThrowSpeed, FMath::Clamp(Charge, 0.0f, 1.0f));
	return LightSpeed * FMath::Lerp(1.0f, HeavyThrowScale, Weight);
}

FVector UGrabComponent::GetThrowVelocity() const
{
	const UPrimitiveComponent* Held = PhysicsHandle->GetGrabbedComponent();
	const FVector Start = Held->GetCenterOfMass();
	FVector ViewLocation;
	FRotator ViewRotation;
	if (!GetView(ViewLocation, ViewRotation))
	{
		return FVector::ZeroVector;
	}

	// The camera sits beside the character, so aim the object at the point under the dot.
	const FVector Aim = ViewRotation.Vector();
	FVector AimPoint = ViewLocation + Aim * ThrowAimRange;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ThrowAim), false, GetOwner());
	Params.AddIgnoredComponent(Held);
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, AimPoint, ECC_Visibility, Params))
	{
		AimPoint = Hit.ImpactPoint;
	}

	// A point beside or behind the object would throw it sideways, so use the plain aim direction.
	const FVector ToAimPoint = AimPoint - Start;
	const bool bPointIsAhead = FVector::DotProduct(ToAimPoint, Aim) > HeldRadius;
	const FVector Direction = bPointIsAhead ? ToAimPoint.GetSafeNormal() : Aim;
	return Direction * GetThrowSpeed(GetCharge(), Held->GetMass());
}

TArray<FVector> UGrabComponent::PredictThrow() const
{
	TArray<FVector> Points;
	if (!IsHolding())
	{
		return Points;
	}

	const UPrimitiveComponent* Held = PhysicsHandle->GetGrabbedComponent();
	FPredictProjectilePathParams Params(HeldRadius * 0.5f, Held->GetCenterOfMass(), GetThrowVelocity(), 3.0f);
	Params.bTraceWithCollision = true;
	Params.bTraceWithChannel = true;
	Params.TraceChannel = ECC_Visibility;
	Params.ActorsToIgnore.Add(GetOwner());
	Params.ActorsToIgnore.Add(Held->GetOwner());

	FPredictProjectilePathResult Result;
	UGameplayStatics::PredictProjectilePath(this, Params, Result);
	for (const FPredictProjectilePathPointData& Point : Result.PathData)
	{
		Points.Add(Point.Location);
	}
	return Points;
}

bool UGrabComponent::IsHolding() const
{
	return PhysicsHandle && IsValid(PhysicsHandle->GetGrabbedComponent());
}

UPrimitiveComponent* UGrabComponent::FindTarget() const
{
	FVector ViewLocation;
	FRotator ViewRotation;
	const UWorld* World = GetWorld();
	if (!World || !GetView(ViewLocation, ViewRotation))
	{
		return nullptr;
	}

	// Follow the camera's aim line, but skip the part behind the character.
	const FVector Aim = ViewRotation.Vector();
	const FVector ToCharacter = GetOwner()->GetActorLocation() - ViewLocation;
	const FVector Start = ViewLocation + Aim * FMath::Max(0.0, FVector::DotProduct(ToCharacter, Aim));
	const FVector End = Start + Aim * Reach;

	const FCollisionQueryParams Params(SCENE_QUERY_STAT(GrabTarget), false, GetOwner());
	FHitResult DirectHit;
	if (World->LineTraceSingleByChannel(DirectHit, Start, End, ECC_Visibility, Params) && CanGrab(DirectHit))
	{
		return DirectHit.GetComponent();
	}

	// Nothing dead center, so accept an object close to the aim line if it is in plain view.
	TArray<FHitResult> NearHits;
	World->SweepMultiByObjectType(NearHits, Start, End, FQuat::Identity,
								  FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects),
								  FCollisionShape::MakeSphere(AimRadius), Params);
	for (const FHitResult& NearHit : NearHits)
	{
		if (!CanGrab(NearHit))
		{
			continue;
		}

		FHitResult Blocker;
		const bool bBlocked =
			World->LineTraceSingleByChannel(Blocker, Start, NearHit.ImpactPoint, ECC_Visibility, Params);
		if (!bBlocked || Blocker.GetComponent() == NearHit.GetComponent())
		{
			return NearHit.GetComponent();
		}
	}
	return nullptr;
}

bool UGrabComponent::IsWithinLimits(const float Distance, const float Mass) const
{
	return Distance <= Reach && Mass <= MaxCarryMass;
}

float UGrabComponent::GetFollowSpeed(const float Mass) const
{
	const float Weight = MaxCarryMass > 0.0f ? FMath::Clamp(Mass / MaxCarryMass, 0.0f, 1.0f) : 1.0f;
	return FMath::Lerp(LightFollowSpeed, HeavyFollowSpeed, Weight);
}

bool UGrabComponent::UpdateStretch(const float Distance, const float DeltaTime)
{
	StretchTime = Distance > BreakDistance ? StretchTime + DeltaTime : 0.0f;
	return StretchTime > BreakDelay;
}

void UGrabComponent::RestoreCollision()
{
	if (UPrimitiveComponent* Target = ModifiedObject.Get())
	{
		Target->SetCollisionResponseToChannel(ECC_Pawn, SavedPawnResponse);
		Target->SetCollisionResponseToChannel(ECC_Camera, SavedCameraResponse);
	}
	ModifiedObject.Reset();
}

bool UGrabComponent::IsClearOfOwner(const UPrimitiveComponent* Target) const
{
	const USceneComponent* Body = GetOwner()->GetRootComponent();
	return !Body || !Target->Bounds.GetBox().Intersect(Body->Bounds.GetBox());
}

bool UGrabComponent::CanGrab(const FHitResult& Hit) const
{
	const UPrimitiveComponent* Target = Hit.GetComponent();
	return Target && Target->IsSimulatingPhysics() &&
		   IsWithinLimits(FVector::Dist(GetOwner()->GetActorLocation(), Hit.ImpactPoint), Target->GetMass());
}

bool UGrabComponent::GetView(FVector& OutLocation, FRotator& OutRotation) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const AController* ViewController = Pawn ? Pawn->GetController() : nullptr;
	if (!ViewController)
	{
		return false;
	}
	ViewController->GetPlayerViewPoint(OutLocation, OutRotation);
	return true;
}
