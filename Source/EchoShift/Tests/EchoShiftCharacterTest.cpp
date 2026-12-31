// Copyright (c) 2026 Michael Stoffer. All rights reserved.

#include "CoreMinimal.h"
#include "EchoShiftCharacter.h"
#include "EchoShiftGameMode.h"
#include "GameFramework/SpringArmComponent.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEchoShiftCharacterDefaultsTest, "EchoShift.Character.Defaults",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FEchoShiftCharacterDefaultsTest::RunTest(const FString& Parameters)
{
	const AEchoShiftCharacter* Character = GetDefault<AEchoShiftCharacter>();
	TestTrue(TEXT("Walk speed is positive"), Character->GetWalkSpeed() > 0.0f);
	TestTrue(TEXT("Sprint is faster than walk"), Character->GetSprintSpeed() > Character->GetWalkSpeed());
	TestTrue(TEXT("Camera distance is positive"), Character->GetCameraDistance() > 0.0f);

	const USpringArmComponent* Boom = Character->GetCameraBoom();
	if (TestNotNull(TEXT("Camera boom exists"), Boom))
	{
		TestTrue(TEXT("Camera avoids walls"), Boom->bDoCollisionTest);
	}

	const AEchoShiftGameMode* GameMode = GetDefault<AEchoShiftGameMode>();
	TestTrue(TEXT("Game mode spawns the character"),
			 GameMode->DefaultPawnClass.Get() == AEchoShiftCharacter::StaticClass());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
