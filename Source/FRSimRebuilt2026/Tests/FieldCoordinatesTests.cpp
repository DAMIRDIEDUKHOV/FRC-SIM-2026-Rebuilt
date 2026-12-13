// FRC REBUILT 2026 Simulator

#include "Core/FieldCoordinates.h"
#include "Field/FieldSubsystem.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFieldCoordinatesKnownPointsTest, "FRSim.Core.FieldCoordinates.KnownPoints",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFieldCoordinatesKnownPointsTest::RunTest(const FString& Parameters)
{
	// Origin: blue wall, right corner.
	TestEqual(TEXT("origin"), FFieldCoordinates::ToUnreal(FVector::ZeroVector), FVector::ZeroVector);
	// 1 m toward red is +100 cm along UE X.
	TestEqual(TEXT("+x"), FFieldCoordinates::ToUnreal(FVector(1, 0, 0)), FVector(100, 0, 0));
	// 1 m to the left of the blue driver is -100 cm along UE Y (handedness flip).
	TestEqual(TEXT("+y"), FFieldCoordinates::ToUnreal(FVector(0, 1, 0)), FVector(0, -100, 0));
	TestEqual(TEXT("+z"), FFieldCoordinates::ToUnreal(FVector(0, 0, 1)), FVector(0, 0, 100));
	// Field center, measured on the imported CAD: UE (827.05, -403.45).
	const FVector Center = FFieldCoordinates::ToUnreal(FFieldCoordinates::FieldCenterMeters());
	TestTrue(TEXT("center x"), FMath::IsNearlyEqual(Center.X, 827.05, 0.01));
	TestTrue(TEXT("center y"), FMath::IsNearlyEqual(Center.Y, -403.45, 0.01));
	// Far (red) corner on the far-side guardrail.
	TestEqual(TEXT("red far corner"),
		FFieldCoordinates::ToUnreal(FVector(FFieldCoordinates::FieldLengthMeters, FFieldCoordinates::FieldWidthMeters, 0)),
		FVector(1654.1, -806.9, 0), 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFieldCoordinatesRoundTripTest, "FRSim.Core.FieldCoordinates.RoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFieldCoordinatesRoundTripTest::RunTest(const FString& Parameters)
{
	const FVector Points[] = { FVector(0.3, 7.9, 1.2), FVector(16.0, 0.5, 0.0), FVector(-1.0, -2.0, 3.0) };
	for (const FVector& P : Points)
	{
		TestEqual(TEXT("position round trip"), FFieldCoordinates::FromUnreal(FFieldCoordinates::ToUnreal(P)), P, 1e-6f);
		TestEqual(TEXT("velocity round trip"), FFieldCoordinates::VelocityFromUnreal(FFieldCoordinates::VelocityToUnreal(P)), P, 1e-6f);
	}
	// Velocity scaling: 1 m/s toward red is 100 cm/s along UE X.
	TestEqual(TEXT("velocity scale"), FFieldCoordinates::VelocityToUnreal(FVector(1, 0, 0)), FVector(100, 0, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFieldCoordinatesHeadingTest, "FRSim.Core.FieldCoordinates.Heading",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFieldCoordinatesHeadingTest::RunTest(const FString& Parameters)
{
	// Facing red (+X): yaw 0.
	TestTrue(TEXT("0"), FMath::IsNearlyZero(FFieldCoordinates::HeadingToUnrealYaw(0.0)));
	// Turning CCW 90 deg (facing +Y, left) is UE yaw -90.
	TestTrue(TEXT("+90 ccw"), FMath::IsNearlyEqual(FFieldCoordinates::HeadingToUnrealYaw(UE_DOUBLE_HALF_PI), -90.0, 1e-9));
	// A heading must point the same way as its converted direction vector.
	for (double H = -3.0; H <= 3.0; H += 0.5)
	{
		const FVector FieldDir(FMath::Cos(H), FMath::Sin(H), 0);
		const FVector UeDir = FRotator(0, FFieldCoordinates::HeadingToUnrealYaw(H), 0).Vector();
		TestEqual(TEXT("heading matches direction"), UeDir, FFieldCoordinates::DirectionToUnreal(FieldDir), 1e-6f);
		TestTrue(TEXT("heading round trip"),
			FMath::IsNearlyEqual(FFieldCoordinates::UnrealYawToHeading(FFieldCoordinates::HeadingToUnrealYaw(H)), H, 1e-9));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFieldTagParseTest, "FRSim.Field.TagParsing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFieldTagParseTest::RunTest(const FString& Parameters)
{
	FFieldElementInfo Info;
	const bool bOk = UFieldSubsystem::ParseTags(
		{ FName("FieldElement.Bump"), FName("Alliance.Red"), FName("CAD.GE-26100__Bump_<2>"), FName("Side.TableSide") }, Info);
	TestTrue(TEXT("is element"), bOk);
	TestTrue(TEXT("type"), Info.Type == EFieldElementType::Bump);
	TestTrue(TEXT("alliance"), Info.Alliance == EFieldAlliance::Red);
	TestTrue(TEXT("side"), Info.Side == EFieldSide::TableSide);

	FFieldElementInfo Tag;
	TestTrue(TEXT("apriltag"), UFieldSubsystem::ParseTags({ FName("FieldElement.AprilTag"), FName("AprilTagID.26") }, Tag));
	TestEqual(TEXT("apriltag id"), Tag.AprilTagId, 26);

	FFieldElementInfo None;
	TestFalse(TEXT("plain actor"), UFieldSubsystem::ParseTags({ FName("FieldGroup") }, None));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
