// Copyright (c) 2026 Michael Stoffer. All rights reserved.

#include "EchoShiftCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EchoShift.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GrabComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AEchoShiftCharacter::AEchoShiftCharacter()
{
	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	// The body turns smoothly to face where the camera looks, so a held object stays in view.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = false;
	Movement->bUseControllerDesiredRotation = true;
	Movement->RotationRate = FRotator(0.0f, 720.0f, 0.0f);
	Movement->AirControl = 0.35f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetRelativeLocation(FVector(0.0f, 0.0f, 60.0f));
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bDoCollisionTest = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	Grabber = CreateDefaultSubobject<UGrabComponent>(TEXT("Grabber"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

	PlaceholderBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderBody"));
	PlaceholderBody->SetupAttachment(RootComponent);
	PlaceholderBody->SetStaticMesh(CylinderMesh.Object);
	PlaceholderBody->SetRelativeLocation(FVector(0.0f, 0.0f, -6.0f));
	PlaceholderBody->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.8f));
	PlaceholderBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PlaceholderFace = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderFace"));
	PlaceholderFace->SetupAttachment(RootComponent);
	PlaceholderFace->SetStaticMesh(CubeMesh.Object);
	PlaceholderFace->SetRelativeLocation(FVector(30.0f, 0.0f, 60.0f));
	PlaceholderFace->SetRelativeScale3D(FVector(0.2f, 0.3f, 0.15f));
	PlaceholderFace->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AEchoShiftCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// Config values load after the constructor runs, so they are applied here.
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->JumpZVelocity = JumpSpeed;
	CameraBoom->TargetArmLength = CameraDistance;
	CameraBoom->SocketOffset = FVector(0.0f, ShoulderOffset, 0.0f);
}

void AEchoShiftCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInput)
	{
		UE_LOG(LogEchoShift, Error, TEXT("Enhanced Input is required. Check Config/DefaultInput.ini."));
		return;
	}

	CreateInput();

	if (const APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem =
				ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			InputSubsystem->AddMappingContext(GameplayInput, 0);
		}
	}

	EnhancedInput->BindAction(MoveInput, ETriggerEvent::Triggered, this, &AEchoShiftCharacter::HandleMove);
	EnhancedInput->BindAction(MouseLookInput, ETriggerEvent::Triggered, this, &AEchoShiftCharacter::HandleMouseLook);
	EnhancedInput->BindAction(StickLookInput, ETriggerEvent::Triggered, this, &AEchoShiftCharacter::HandleStickLook);
	EnhancedInput->BindAction(JumpInput, ETriggerEvent::Started, this, &ACharacter::Jump);
	EnhancedInput->BindAction(JumpInput, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	EnhancedInput->BindAction(SprintInput, ETriggerEvent::Started, this, &AEchoShiftCharacter::StartSprint);
	EnhancedInput->BindAction(SprintInput, ETriggerEvent::Completed, this, &AEchoShiftCharacter::StopSprint);
	EnhancedInput->BindAction(GrabInput, ETriggerEvent::Started, this, &AEchoShiftCharacter::HandleGrab);
	EnhancedInput->BindAction(ThrowInput, ETriggerEvent::Started, this, &AEchoShiftCharacter::StartThrow);
	EnhancedInput->BindAction(ThrowInput, ETriggerEvent::Completed, this, &AEchoShiftCharacter::ReleaseThrow);
}

void AEchoShiftCharacter::CreateInput()
{
	if (GameplayInput)
	{
		return;
	}

	const auto MakeAction = [this](const FName Name, const EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(this, Name);
		Action->ValueType = Type;
		return Action;
	};
	MoveInput = MakeAction(TEXT("MoveInput"), EInputActionValueType::Axis2D);
	MoveInput->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative; // Opposite keys cancel out.
	MouseLookInput = MakeAction(TEXT("MouseLookInput"), EInputActionValueType::Axis2D);
	StickLookInput = MakeAction(TEXT("StickLookInput"), EInputActionValueType::Axis2D);
	JumpInput = MakeAction(TEXT("JumpInput"), EInputActionValueType::Boolean);
	SprintInput = MakeAction(TEXT("SprintInput"), EInputActionValueType::Boolean);
	GrabInput = MakeAction(TEXT("GrabInput"), EInputActionValueType::Boolean);
	ThrowInput = MakeAction(TEXT("ThrowInput"), EInputActionValueType::Boolean);

	GameplayInput = NewObject<UInputMappingContext>(this, TEXT("GameplayInput"));

	// Keys report on X. Swizzle moves that to Y, which is forward and back.
	const auto MapMoveKey = [this](const FKey& Key, const bool bForwardAxis, const bool bNegative)
	{
		FEnhancedActionKeyMapping& Mapping = GameplayInput->MapKey(MoveInput, Key);
		if (bForwardAxis)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(GameplayInput));
		}
		if (bNegative)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(GameplayInput));
		}
	};
	MapMoveKey(EKeys::W, true, false);
	MapMoveKey(EKeys::S, true, true);
	MapMoveKey(EKeys::D, false, false);
	MapMoveKey(EKeys::A, false, true);

	const auto MapStick = [this](const UInputAction* Action, const FKey& Key)
	{
		FEnhancedActionKeyMapping& Mapping = GameplayInput->MapKey(Action, Key);
		Mapping.Modifiers.Add(NewObject<UInputModifierDeadZone>(GameplayInput));
	};
	MapStick(MoveInput, EKeys::Gamepad_Left2D);
	MapStick(StickLookInput, EKeys::Gamepad_Right2D);

	GameplayInput->MapKey(MouseLookInput, EKeys::Mouse2D);
	GameplayInput->MapKey(JumpInput, EKeys::SpaceBar);
	GameplayInput->MapKey(JumpInput, EKeys::Gamepad_FaceButton_Bottom);
	GameplayInput->MapKey(SprintInput, EKeys::LeftShift);
	GameplayInput->MapKey(SprintInput, EKeys::Gamepad_LeftShoulder);
	GameplayInput->MapKey(GrabInput, EKeys::E);
	GameplayInput->MapKey(GrabInput, EKeys::Gamepad_FaceButton_Left);
	GameplayInput->MapKey(ThrowInput, EKeys::LeftMouseButton);
	GameplayInput->MapKey(ThrowInput, EKeys::Gamepad_RightTrigger);
}

void AEchoShiftCharacter::HandleMove(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();
	const FRotationMatrix Facing(FRotator(0.0f, GetControlRotation().Yaw, 0.0f));
	AddMovementInput(Facing.GetUnitAxis(EAxis::X), Input.Y);
	AddMovementInput(Facing.GetUnitAxis(EAxis::Y), Input.X);
}

void AEchoShiftCharacter::HandleMouseLook(const FInputActionValue& Value)
{
	// Mouse input is distance moved since last frame, so it is not scaled by frame time.
	const FVector2D Turn = Value.Get<FVector2D>() * MouseSensitivity;
	AddControllerYawInput(Turn.X);
	AddControllerPitchInput(Turn.Y);
}

void AEchoShiftCharacter::HandleStickLook(const FInputActionValue& Value)
{
	const FVector2D Turn = Value.Get<FVector2D>() * StickLookSpeed * GetWorld()->GetDeltaSeconds();
	AddControllerYawInput(Turn.X);
	AddControllerPitchInput(Turn.Y);
}

void AEchoShiftCharacter::HandleGrab()
{
	Grabber->ToggleGrab();
}

void AEchoShiftCharacter::StartThrow()
{
	Grabber->StartCharge();
}

void AEchoShiftCharacter::ReleaseThrow()
{
	Grabber->ReleaseCharge();
}

void AEchoShiftCharacter::StartSprint()
{
	GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}

void AEchoShiftCharacter::StopSprint()
{
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void AEchoShiftCharacter::SpawnTestProps()
{
#if !UE_BUILD_SHIPPING
	const FTransform Origin(FRotator(0.0f, GetControlRotation().Yaw, 0.0f), GetActorLocation());

	const auto SpawnBox = [this, &Origin](const FVector& Offset, const FVector& Scale, const float Mass)
	{
		AStaticMeshActor* Prop =
			GetWorld()->SpawnActor<AStaticMeshActor>(Origin.TransformPosition(Offset), Origin.Rotator());
		if (!Prop)
		{
			return;
		}

		UStaticMeshComponent* Box = Prop->GetStaticMeshComponent();
		Box->SetMobility(EComponentMobility::Movable);
		Box->SetStaticMesh(PlaceholderFace->GetStaticMesh());
		Box->SetWorldScale3D(Scale);
		if (Mass > 0.0f)
		{
			Box->SetCollisionProfileName(TEXT("PhysicsActor"));
			Box->SetSimulatePhysics(true);
			Box->SetMassOverrideInKg(NAME_None, Mass, true);
		}
	};

	// Left to right: light, medium, heavy, and too heavy to lift. The wall does not move.
	SpawnBox(FVector(300.0f, -225.0f, 0.0f), FVector(0.3f), 2.0f);
	SpawnBox(FVector(300.0f, -75.0f, 0.0f), FVector(0.45f), 20.0f);
	SpawnBox(FVector(300.0f, 75.0f, 0.0f), FVector(0.6f), 45.0f);
	SpawnBox(FVector(300.0f, 225.0f, 0.0f), FVector(0.8f), 90.0f);
	SpawnBox(FVector(800.0f, 0.0f, 30.0f), FVector(0.2f, 4.0f, 2.5f), 0.0f);

	// Flat floor markers with no collision, so they do not affect where an object lands.
	const float FloorOffset = 1.0f - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const auto SpawnMarker = [this, &Origin, FloorOffset](const float X, const float Y, const float Radius)
	{
		AStaticMeshActor* Marker = GetWorld()->SpawnActor<AStaticMeshActor>(
			Origin.TransformPosition(FVector(X, Y, FloorOffset)), Origin.Rotator());
		if (!Marker)
		{
			return;
		}

		UStaticMeshComponent* Disc = Marker->GetStaticMeshComponent();
		Disc->SetMobility(EComponentMobility::Movable);
		Disc->SetStaticMesh(PlaceholderBody->GetStaticMesh());
		Disc->SetWorldScale3D(FVector(Radius / 50.0f, Radius / 50.0f, 0.04f));
		Disc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (UMaterialInstanceDynamic* Paint = Disc->CreateDynamicMaterialInstance(0))
		{
			Paint->SetVectorParameterValue(TEXT("Color"), FLinearColor::Red);
		}
	};

	// Throw from the small marker. The large one is 1 m in radius, centered 8 m away and 30 degrees to the left.
	SpawnMarker(0.0f, 0.0f, 25.0f);
	SpawnMarker(692.8f, -400.0f, 100.0f);
#endif
}
