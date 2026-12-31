// Copyright (c) 2026 Michael Stoffer. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EchoShiftCharacter.generated.h"

class UCameraComponent;
class UGrabComponent;
class UInputAction;
class UInputMappingContext;
class USpringArmComponent;
class UStaticMeshComponent;
struct FInputActionValue;

/**
 * Third-person player with an over-the-shoulder camera.
 * Tuning values are read from Config/DefaultGame.ini, so they can change without recompiling.
 */
UCLASS(Config = Game)
class ECHOSHIFT_API AEchoShiftCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AEchoShiftCharacter();

	virtual void PostInitializeComponents() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	/** Console command: places crates, a wall, and a throw target 8 m from the player. */
	UFUNCTION(Exec)
	void SpawnTestProps();

	const USpringArmComponent* GetCameraBoom() const
	{
		return CameraBoom;
	}
	float GetWalkSpeed() const
	{
		return WalkSpeed;
	}
	float GetSprintSpeed() const
	{
		return SprintSpeed;
	}
	float GetCameraDistance() const
	{
		return CameraDistance;
	}

protected:
	/** Ground speed in cm/s. */
	UPROPERTY(Config, EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
	float WalkSpeed = 300.0f;

	/** Ground speed in cm/s while sprint is held. */
	UPROPERTY(Config, EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
	float SprintSpeed = 700.0f;

	/** Upward speed at the start of a jump, in cm/s. */
	UPROPERTY(Config, EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
	float JumpSpeed = 500.0f;

	/** Distance from the shoulder to the camera, in cm. */
	UPROPERTY(Config, EditDefaultsOnly, BlueprintReadOnly, Category = "Camera")
	float CameraDistance = 420.0f;

	/** Sideways camera offset in cm. Positive looks over the right shoulder. */
	UPROPERTY(Config, EditDefaultsOnly, BlueprintReadOnly, Category = "Camera")
	float ShoulderOffset = 60.0f;

	/** Degrees turned per unit of mouse movement. */
	UPROPERTY(Config, EditDefaultsOnly, BlueprintReadOnly, Category = "Camera")
	float MouseSensitivity = 0.12f;

	/** Degrees turned per second at full stick. */
	UPROPERTY(Config, EditDefaultsOnly, BlueprintReadOnly, Category = "Camera")
	float StickLookSpeed = 160.0f;

private:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UGrabComponent> Grabber;

	/** Placeholder body, until there is an animated character. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PlaceholderBody;

	/** Placeholder marker that shows which way the character faces. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PlaceholderFace;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> GameplayInput;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveInput;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MouseLookInput;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> StickLookInput;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> JumpInput;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SprintInput;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> GrabInput;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ThrowInput;

	void CreateInput();

	void HandleMove(const FInputActionValue& Value);
	void HandleMouseLook(const FInputActionValue& Value);
	void HandleStickLook(const FInputActionValue& Value);
	void HandleGrab();
	void StartThrow();
	void ReleaseThrow();
	void StartSprint();
	void StopSprint();
};
