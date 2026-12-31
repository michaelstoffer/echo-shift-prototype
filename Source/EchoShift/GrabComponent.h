// Copyright (c) 2026 Michael Stoffer. All rights reserved.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "GrabComponent.generated.h"

class UPhysicsHandleComponent;
class UPrimitiveComponent;
struct FHitResult;

/**
 * Lets the owning pawn pick up, carry, drop, and throw objects that simulate physics.
 * Tuning values are read from Config/DefaultGame.ini, so they can change without recompiling.
 */
UCLASS(Config = Game)
class ECHOSHIFT_API UGrabComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGrabComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
							   FActorComponentTickFunction* ThisTickFunction) override;

	/** Drops the held object, or grabs the one being aimed at. */
	void ToggleGrab();
	void Drop();

	/** Starts building up a throw. Does nothing unless an object is held. */
	void StartCharge();

	/** Throws the held object at the current charge. Does nothing if no charge was started. */
	void ReleaseCharge();

	bool IsHolding() const;
	bool IsCharging() const
	{
		return bCharging;
	}

	/** Throw charge from 0 to 1. */
	float GetCharge() const;

	/** Launch speed in cm/s for a charge from 0 to 1 and a mass in kg. */
	float GetThrowSpeed(float Charge, float Mass) const;

	/** Points along the path a throw would take right now, ending where it first hits something. */
	TArray<FVector> PredictThrow() const;

	/** The object that a grab would pick up right now, or null. */
	UPrimitiveComponent* FindTarget() const;

	/** True if an object at this distance (cm) and mass (kg) can be picked up. */
	bool IsWithinLimits(float Distance, float Mass) const;

	/** How quickly a held object catches up with its target. Heavier objects are slower. */
	float GetFollowSpeed(float Mass) const;

	/** Tracks how long the object has been too far from its target. True once it should be released. */
	bool UpdateStretch(float Distance, float DeltaTime);

	float GetReach() const
	{
		return Reach;
	}
	float GetMaxCarryMass() const
	{
		return MaxCarryMass;
	}
	float GetBreakDistance() const
	{
		return BreakDistance;
	}
	float GetBreakDelay() const
	{
		return BreakDelay;
	}

protected:
	/** Farthest grab from the character, in cm. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Grab")
	float Reach = 250.0f;

	/** Aim forgiveness around the center of the screen, in cm. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Grab")
	float AimRadius = 15.0f;

	/** Heaviest object that can be lifted, in kg. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Grab")
	float MaxCarryMass = 50.0f;

	/** Gap between the character's center and the held object's surface, in cm. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Grab")
	float HoldDistance = 100.0f;

	/** Catch-up rate for a weightless object. Higher is snappier. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Grab")
	float LightFollowSpeed = 15.0f;

	/** Catch-up rate for an object at MaxCarryMass. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Grab")
	float HeavyFollowSpeed = 5.0f;

	/** The object is released when it stays this far from its target, in cm. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Grab")
	float BreakDistance = 200.0f;

	/** Seconds past BreakDistance before release, so a quick turn does not drop the object. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Grab")
	float BreakDelay = 0.3f;

	/** Seconds to reach a full charge. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Throw")
	float ChargeDuration = 1.0f;

	/** Launch speed of a weightless object for a quick tap, in cm/s. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Throw")
	float MinThrowSpeed = 300.0f;

	/** Launch speed of a weightless object at full charge, in cm/s. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Throw")
	float MaxThrowSpeed = 1400.0f;

	/** Share of the launch speed left for an object at MaxCarryMass. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Throw")
	float HeavyThrowScale = 0.45f;

private:
	UPROPERTY(Transient)
	TObjectPtr<UPhysicsHandleComponent> PhysicsHandle;

	/** Object whose collision is changed while it is held, and until it is clear of the character. */
	TWeakObjectPtr<UPrimitiveComponent> ModifiedObject;
	ECollisionResponse SavedPawnResponse = ECR_Block;
	ECollisionResponse SavedCameraResponse = ECR_Block;
	bool bSavedGravity = true;

	/** Object rotation relative to the view yaw at the moment of the grab. */
	FQuat HeldRotation = FQuat::Identity;
	float HeldRadius = 0.0f;
	float StretchTime = 0.0f;
	float ChargeTime = 0.0f;
	bool bCharging = false;

	void Grab(UPrimitiveComponent* Target);
	FVector GetThrowVelocity() const;
	void RestoreCollision();
	bool IsClearOfOwner(const UPrimitiveComponent* Target) const;
	bool CanGrab(const FHitResult& Hit) const;
	bool GetView(FVector& OutLocation, FRotator& OutRotation) const;
};
