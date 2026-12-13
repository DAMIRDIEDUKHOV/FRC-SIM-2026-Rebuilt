// FRC REBUILT 2026 Simulator

#include "Camera/FieldCameraMath.h"
#include "Core/FieldCoordinates.h"

FFieldCameraPose FFieldCameraMath::OrbitPose(const FVector& TargetUe, double YawDeg, double PitchDeg, double DistanceCm, float Fov)
{
	FFieldCameraPose Pose;
	Pose.Rotation = FRotator(PitchDeg, YawDeg, 0.0);
	Pose.Location = TargetUe - Pose.Rotation.Vector() * DistanceCm;
	Pose.FieldOfView = Fov;
	return Pose;
}

FFieldCameraPose FFieldCameraMath::TopDownPose()
{
	FFieldCameraPose Pose;
	FVector Centre = FFieldCoordinates::FieldCenterMeters();
	Centre.Z = TopDownHeightMeters;
	Pose.Location = FFieldCoordinates::ToUnreal(Centre);
	// Looking straight down. Yaw -90 puts camera-right on +X (toward red) and camera-up on
	// field +Y (far-side guardrail), the usual "blue left, scoring table at the bottom" plan.
	Pose.Rotation = FRotator(-90.0, -90.0, 0.0);
	Pose.bOrthographic = true;
	Pose.OrthoWidth = TopDownWidthMeters * FFieldCoordinates::UnrealUnitsPerMeter;
	// Perspective FOV that frames the same width at this height, so the switch to ortho at
	// the end of a blend barely changes the picture.
	Pose.FieldOfView = 2.0 * FMath::RadiansToDegrees(FMath::Atan((TopDownWidthMeters * 0.5) / TopDownHeightMeters));
	return Pose;
}

double FFieldCameraMath::IsometricDefaultYaw()
{
	// View direction in the field frame is (+1, +1) (toward red and the far side). In Unreal
	// that is (+1, -1), i.e. yaw -45.
	return -45.0;
}

double FFieldCameraMath::IsometricDistanceCm()
{
	// Seen along the diagonal, the field's projected half-width is (L + W) / (2 * sqrt 2) and its
	// projected half-height is that times sin(pitch). Fit both at a 16:9 view, plus a margin.
	const double HalfWidthM = (FFieldCoordinates::FieldLengthMeters + FFieldCoordinates::FieldWidthMeters) / (2.0 * UE_SQRT_2) + 0.8;
	const double HalfHeightM = HalfWidthM * FMath::Sin(FMath::DegreesToRadians(-IsometricPitchDeg)) + 0.8;
	const double TanH = FMath::Tan(FMath::DegreesToRadians(IsometricFov * 0.5));
	const double TanV = TanH / (16.0 / 9.0);
	return FMath::Max(HalfWidthM / TanH, HalfHeightM / TanV) * FFieldCoordinates::UnrealUnitsPerMeter;
}

FFieldCameraPose FFieldCameraMath::DriverStationPose(bool bBlue, const FVector& StationMinMeters, const FVector& StationMaxMeters)
{
	const double EyeX = bBlue ? StationMinMeters.X - DriverBehindStationMeters : StationMaxMeters.X + DriverBehindStationMeters;
	const double EyeY = (StationMinMeters.Y + StationMaxMeters.Y) * 0.5;
	const FVector EyeM(EyeX, EyeY, DriverEyeHeightMeters);
	// Drivers face straight down the field; aim at the carpet at mid-field in their own lane.
	const FVector LookM(FFieldCoordinates::FieldLengthMeters * 0.5, EyeY, 0.0);

	FFieldCameraPose Pose;
	Pose.Location = FFieldCoordinates::ToUnreal(EyeM);
	Pose.Rotation = (FFieldCoordinates::ToUnreal(LookM) - Pose.Location).Rotation();
	Pose.FieldOfView = DriverFov;
	return Pose;
}

double FFieldCameraMath::FitDistanceCm(double RadiusCm, float Fov, float AspectRatio)
{
	const double HalfH = FMath::DegreesToRadians(FMath::Clamp(Fov, 5.f, 170.f) * 0.5);
	const double HalfV = FMath::Atan(FMath::Tan(HalfH) / FMath::Max(AspectRatio, 0.1f));
	return RadiusCm / FMath::Sin(FMath::Min(HalfH, HalfV));
}

float FFieldCameraMath::Ease(float Alpha)
{
	const float T = FMath::Clamp(Alpha, 0.f, 1.f);
	return T * T * (3.f - 2.f * T);
}

FFieldCameraPose FFieldCameraMath::Blend(const FFieldCameraPose& From, const FFieldCameraPose& To, float Alpha)
{
	if (Alpha <= 0.f)
	{
		FFieldCameraPose P = From;
		return P;
	}
	if (Alpha >= 1.f)
	{
		return To;
	}
	FFieldCameraPose P;
	P.Location = FMath::Lerp(From.Location, To.Location, (double)Alpha);
	P.Rotation = FQuat::Slerp(From.Rotation.Quaternion(), To.Rotation.Quaternion(), Alpha).Rotator();
	P.FieldOfView = FMath::Lerp(From.FieldOfView, To.FieldOfView, Alpha);
	P.OrthoWidth = FMath::Lerp(From.OrthoWidth, To.OrthoWidth, Alpha);
	P.bOrthographic = false;
	return P;
}
