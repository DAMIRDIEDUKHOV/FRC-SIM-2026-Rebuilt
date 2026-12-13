// FRC REBUILT 2026 Simulator

#include "Camera/FieldCameraMath.h"
#include "Core/FieldCoordinates.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	/** Distance (cm) from a point to the camera's view ray. */
	double DistanceFromViewRay(const FFieldCameraPose& P, const FVector& PointUe)
	{
		return FMath::PointDistToLine(PointUe, P.Rotation.Vector(), P.Location);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFieldCameraTopDownTest, "FRSim.Camera.TopDown",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFieldCameraTopDownTest::RunTest(const FString& Parameters)
{
	const FFieldCameraPose P = FFieldCameraMath::TopDownPose();
	const FRotationMatrix R(P.Rotation);
	TestTrue(TEXT("orthographic"), P.bOrthographic);
	TestTrue(TEXT("looks straight down"), R.GetScaledAxis(EAxis::X).Equals(FVector(0, 0, -1), 1e-4));
	// Screen right = toward red (+X field = +X Unreal); screen up = far side (+Y field = -Y Unreal).
	TestTrue(TEXT("red on the right"), R.GetScaledAxis(EAxis::Y).Equals(FVector(1, 0, 0), 1e-4));
	TestTrue(TEXT("far side at the top"), R.GetScaledAxis(EAxis::Z).Equals(FVector(0, -1, 0), 1e-4));
	TestTrue(TEXT("centred on the field"), DistanceFromViewRay(P, FFieldCoordinates::ToUnreal(FFieldCoordinates::FieldCenterMeters())) < 0.1);
	TestTrue(TEXT("whole length visible"), P.OrthoWidth >= FFieldCoordinates::FieldLengthMeters * 100.0);
	// The perspective FOV used during the blend frames the same width at the camera height.
	const double PerspWidth = 2.0 * P.Location.Z * FMath::Tan(FMath::DegreesToRadians(P.FieldOfView * 0.5));
	TestTrue(TEXT("perspective matches ortho width"), FMath::IsNearlyEqual(PerspWidth, (double)P.OrthoWidth, 1.0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFieldCameraIsometricTest, "FRSim.Camera.Isometric",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFieldCameraIsometricTest::RunTest(const FString& Parameters)
{
	const FVector Centre = FFieldCoordinates::ToUnreal(FFieldCoordinates::FieldCenterMeters());
	const double Dist = FFieldCameraMath::IsometricDistanceCm();
	const FFieldCameraPose P = FFieldCameraMath::OrbitPose(Centre, FFieldCameraMath::IsometricDefaultYaw(),
		FFieldCameraMath::IsometricPitchDeg, Dist, FFieldCameraMath::IsometricFov);
	TestTrue(TEXT("looks at the centre"), DistanceFromViewRay(P, Centre) < 0.1);
	TestTrue(TEXT("at the requested distance"), FMath::IsNearlyEqual(FVector::Dist(P.Location, Centre), Dist, 0.1));
	const FVector EyeM = FFieldCoordinates::FromUnreal(P.Location);
	TestTrue(TEXT("viewed from the blue / scoring-table corner"), EyeM.X < 0.0 && EyeM.Y < 0.0 && EyeM.Z > 5.0);

	// All four field corners inside the view (16:9).
	const FRotationMatrix R(P.Rotation);
	const double TanH = FMath::Tan(FMath::DegreesToRadians(FFieldCameraMath::IsometricFov * 0.5));
	const double TanV = TanH / (16.0 / 9.0);
	const double L = FFieldCoordinates::FieldLengthMeters, W = FFieldCoordinates::FieldWidthMeters;
	for (const FVector& CornerM : { FVector(0, 0, 0), FVector(L, 0, 0), FVector(0, W, 0), FVector(L, W, 0) })
	{
		const FVector D = FFieldCoordinates::ToUnreal(CornerM) - P.Location;
		const double Fwd = D | R.GetScaledAxis(EAxis::X);
		const bool bInside = Fwd > 0
			&& FMath::Abs((D | R.GetScaledAxis(EAxis::Y)) / Fwd) <= TanH
			&& FMath::Abs((D | R.GetScaledAxis(EAxis::Z)) / Fwd) <= TanV;
		TestTrue(FString::Printf(TEXT("corner (%.1f, %.1f) visible"), CornerM.X, CornerM.Y), bInside);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFieldCameraDriverStationTest, "FRSim.Camera.DriverStation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFieldCameraDriverStationTest::RunTest(const FString& Parameters)
{
	// Footprints measured on the imported CAD (field m): blue Center, red Center.
	const FFieldCameraPose Blue = FFieldCameraMath::DriverStationPose(true, FVector(-0.367, 4.372, 0.0), FVector(0.014, 6.200, 1.988));
	const FFieldCameraPose Red = FFieldCameraMath::DriverStationPose(false, FVector(16.526, 1.870, 0.0), FVector(16.907, 3.698, 1.988));

	const FVector BlueM = FFieldCoordinates::FromUnreal(Blue.Location);
	const FVector RedM = FFieldCoordinates::FromUnreal(Red.Location);
	TestTrue(TEXT("blue eye behind the blue station"), BlueM.X < -0.367);
	TestTrue(TEXT("red eye behind the red station"), RedM.X > 16.907);
	TestTrue(TEXT("blue eye height"), FMath::IsNearlyEqual(BlueM.Z, FFieldCameraMath::DriverEyeHeightMeters, 1e-6));
	TestTrue(TEXT("blue eye centred on its station"), FMath::IsNearlyEqual(BlueM.Y, 5.286, 1e-6));
	// Blue drivers face toward red (+X), red drivers toward blue (-X); both look slightly down.
	TestTrue(TEXT("blue faces +X"), Blue.Rotation.Vector().X > 0.95);
	TestTrue(TEXT("red faces -X"), Red.Rotation.Vector().X < -0.95);
	TestTrue(TEXT("blue looks slightly down"), Blue.Rotation.Pitch < 0.0 && Blue.Rotation.Pitch > -20.0);
	// Field heading convention: blue drivers look along heading 0, red along 180.
	TestTrue(TEXT("blue heading 0"), FMath::IsNearlyEqual(FFieldCoordinates::UnrealYawToHeading(Blue.Rotation.Yaw), 0.0, 1e-6));
	TestTrue(TEXT("red heading 180"), FMath::IsNearlyEqual(FMath::Abs(FFieldCoordinates::UnrealYawToHeading(Red.Rotation.Yaw)), UE_PI, 1e-6));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFieldCameraFocusFitTest, "FRSim.Camera.FocusFit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFieldCameraFocusFitTest::RunTest(const FString& Parameters)
{
	// A sphere at the fit distance touches the narrower frustum side and stays inside.
	for (const float Aspect : { 16.f / 9.f, 4.f / 3.f, 0.75f })
	{
		const double R = 120.0;
		const double D = FFieldCameraMath::FitDistanceCm(R, 50.f, Aspect);
		const double HalfH = FMath::DegreesToRadians(25.0);
		const double HalfV = FMath::Atan(FMath::Tan(HalfH) / Aspect);
		TestTrue(FString::Printf(TEXT("aspect %.2f fits"), Aspect), D * FMath::Sin(FMath::Min(HalfH, HalfV)) >= R - 1e-6);
		TestTrue(FString::Printf(TEXT("aspect %.2f tight"), Aspect), D * FMath::Sin(FMath::Min(HalfH, HalfV)) <= R + 1e-6);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFieldCameraBlendTest, "FRSim.Camera.Blend",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFieldCameraBlendTest::RunTest(const FString& Parameters)
{
	FFieldCameraPose A;
	A.Location = FVector(0, 0, 100);
	A.Rotation = FRotator(0, 170, 0);
	A.FieldOfView = 80.f;
	const FFieldCameraPose B = FFieldCameraMath::TopDownPose();

	// Ease: endpoints, midpoint, monotonic.
	TestEqual(TEXT("ease 0"), FFieldCameraMath::Ease(0.f), 0.f);
	TestEqual(TEXT("ease 1"), FFieldCameraMath::Ease(1.f), 1.f);
	TestEqual(TEXT("ease 0.5"), FFieldCameraMath::Ease(0.5f), 0.5f);
	float Prev = 0.f;
	bool bMonotonic = true;
	for (int32 i = 1; i <= 100; ++i)
	{
		const float V = FFieldCameraMath::Ease(i / 100.f);
		bMonotonic &= V >= Prev;
		Prev = V;
	}
	TestTrue(TEXT("ease monotonic"), bMonotonic);
	TestEqual(TEXT("ease clamps"), FFieldCameraMath::Ease(2.f), 1.f);

	// Endpoints are exact; the projection switches to ortho only at the very end.
	TestTrue(TEXT("start = from"), FFieldCameraMath::Blend(A, B, 0.f).Location.Equals(A.Location));
	const FFieldCameraPose End = FFieldCameraMath::Blend(A, B, 1.f);
	TestTrue(TEXT("end = to"), End.Location.Equals(B.Location) && End.bOrthographic);
	const FFieldCameraPose Mid = FFieldCameraMath::Blend(A, B, 0.5f);
	TestFalse(TEXT("perspective mid-blend"), Mid.bOrthographic);
	TestTrue(TEXT("location halfway"), Mid.Location.Equals((A.Location + B.Location) * 0.5, 0.01));
	TestTrue(TEXT("fov halfway"), FMath::IsNearlyEqual(Mid.FieldOfView, (A.FieldOfView + B.FieldOfView) * 0.5f, 0.01f));
	// Shortest-path rotation: halfway between yaw 170 and yaw 190 (-170) is 180, not 0.
	FFieldCameraPose C = A;
	C.Rotation = FRotator(0, -170, 0);
	const double MidYaw = FRotator::NormalizeAxis(FFieldCameraMath::Blend(A, C, 0.5f).Rotation.Yaw);
	TestTrue(TEXT("shortest-path yaw"), FMath::IsNearlyEqual(FMath::Abs(MidYaw), 180.0, 0.01));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
