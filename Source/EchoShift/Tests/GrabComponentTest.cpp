// Copyright (c) 2026 Michael Stoffer. All rights reserved.

#include "CoreMinimal.h"
#include "GrabComponent.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrabLimitsTest, "EchoShift.Grab.Limits",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGrabLimitsTest::RunTest(const FString& Parameters)
{
	const UGrabComponent* Grabber = GetDefault<UGrabComponent>();
	const float Reach = Grabber->GetReach();
	const float MaxMass = Grabber->GetMaxCarryMass();

	TestTrue(TEXT("Accepts an object at both limits"), Grabber->IsWithinLimits(Reach, MaxMass));
	TestFalse(TEXT("Rejects an object out of reach"), Grabber->IsWithinLimits(Reach + 1.0f, MaxMass));
	TestFalse(TEXT("Rejects an object that is too heavy"), Grabber->IsWithinLimits(Reach, MaxMass + 1.0f));
	TestTrue(TEXT("Heavy objects follow more slowly than light ones"),
			 Grabber->GetFollowSpeed(MaxMass) < Grabber->GetFollowSpeed(1.0f));
	TestTrue(TEXT("Heavy objects still follow"), Grabber->GetFollowSpeed(MaxMass) > 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrabBreakTest, "EchoShift.Grab.BreakDistance",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGrabBreakTest::RunTest(const FString& Parameters)
{
	UGrabComponent* Grabber = NewObject<UGrabComponent>();
	const float Near = Grabber->GetBreakDistance() - 1.0f;
	const float Far = Grabber->GetBreakDistance() + 1.0f;
	const float MostOfDelay = Grabber->GetBreakDelay() * 0.75f;

	TestFalse(TEXT("Holds while close"), Grabber->UpdateStretch(Near, 10.0f));
	TestFalse(TEXT("Holds through a brief stretch"), Grabber->UpdateStretch(Far, MostOfDelay));
	TestFalse(TEXT("Coming back resets the timer"), Grabber->UpdateStretch(Near, MostOfDelay));
	TestFalse(TEXT("Holds through a second brief stretch"), Grabber->UpdateStretch(Far, MostOfDelay));
	TestTrue(TEXT("Releases after a long stretch"), Grabber->UpdateStretch(Far, MostOfDelay));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FThrowSpeedTest, "EchoShift.Grab.ThrowSpeed",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FThrowSpeedTest::RunTest(const FString& Parameters)
{
	const UGrabComponent* Grabber = GetDefault<UGrabComponent>();
	const float Light = 1.0f;
	const float Heavy = Grabber->GetMaxCarryMass();
	const float FullSpeed = Grabber->GetThrowSpeed(1.0f, Light);

	TestTrue(TEXT("A quick tap still throws"), Grabber->GetThrowSpeed(0.0f, Light) > 0.0f);
	TestTrue(TEXT("Charging adds speed"), Grabber->GetThrowSpeed(0.5f, Light) > Grabber->GetThrowSpeed(0.0f, Light));
	TestTrue(TEXT("Full charge is fastest"), FullSpeed > Grabber->GetThrowSpeed(0.5f, Light));
	TestEqual(TEXT("Charge is capped"), Grabber->GetThrowSpeed(2.0f, Light), FullSpeed);
	TestTrue(TEXT("Heavy objects are thrown more slowly"), Grabber->GetThrowSpeed(1.0f, Heavy) < FullSpeed);
	TestTrue(TEXT("Heavy objects still move"), Grabber->GetThrowSpeed(0.0f, Heavy) > 0.0f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
