// Copyright (c) 2026 Michael Stoffer. All rights reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Modules/ModuleManager.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEchoShiftModuleLoadedTest, "EchoShift.Setup.ModuleLoaded",
								 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FEchoShiftModuleLoadedTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("EchoShift module is loaded"), FModuleManager::Get().IsModuleLoaded(TEXT("EchoShift")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
