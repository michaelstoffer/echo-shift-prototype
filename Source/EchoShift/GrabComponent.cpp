// Copyright (c) 2026 Michael Stoffer. All rights reserved.

#include "GrabComponent.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"

namespace
{
// Keeps a held object off the floor and out from above the character's head.
constexpr float MinHoldPitch = -45.0f;
constexpr float MaxHoldPitch = 60.0f;

// Holds the object toward the camera's side, so the body does not hide it.
constexpr float HoldSideOffset = 40.0f;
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
	if (!IsHolding())
	{
		return;
	}

	UPrimitiveComponent* Held = PhysicsHandle->GetGrabbedComponent();
	PhysicsHandle->ReleaseComponent();
	Held->SetEnableGravity(bSavedGravity);
	Held->WakeAllRigidBodies();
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
