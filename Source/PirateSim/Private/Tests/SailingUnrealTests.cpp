#include "CoreMinimal.h"
#include "MarineConversions.h"
#include "marine/sailing.hpp"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// Proves the sailing core and the engine agree on which way is up.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPirateRotationAgrees, "PirateSim.Sailing.RotationAgreesWithEngine",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPirateRotationAgrees::RunTest(const FString& Parameters)
{
	marine::BoatState State;
	State.rotation = PirateUnits::ToMarine(FRotator(12.0, 0.0, 0.0).Quaternion());
	TestTrue(TEXT("Pitch"), FMath::IsNearlyEqual(FMath::RadiansToDegrees(marine::pitch_rad(State)), 12.0, 0.01));
	State.rotation = PirateUnits::ToMarine(FRotator(0.0, 0.0, 12.0).Quaternion());
	TestTrue(TEXT("Heel"), FMath::IsNearlyEqual(FMath::RadiansToDegrees(marine::heel_rad(State)), 12.0, 0.01));
	State.rotation = PirateUnits::ToMarine(FRotator(0.0, 33.0, 0.0).Quaternion());
	TestTrue(TEXT("Heading"), FMath::IsNearlyEqual(FMath::RadiansToDegrees(marine::heading_rad(State)), 33.0, 0.01));

	const FQuat Tilt = FRotator(8.0, 40.0, -5.0).Quaternion();
	const FVector Engine = Tilt.RotateVector(FVector(1.0, 2.0, 3.0));
	const FVector Core = PirateUnits::Raw(marine::rotate(PirateUnits::ToMarine(Tilt), {1.0, 2.0, 3.0}));
	TestTrue(TEXT("Vector rotation"), Engine.Equals(Core, 1e-6));
	return true;
}

#endif
