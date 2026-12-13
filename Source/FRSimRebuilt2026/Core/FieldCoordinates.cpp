// FRC REBUILT 2026 Simulator

#include "Core/FieldCoordinates.h"

FVector FFieldCoordinates::ToUnreal(const FVector& FieldMeters)
{
	return FVector(FieldMeters.X, -FieldMeters.Y, FieldMeters.Z) * UnrealUnitsPerMeter;
}

FVector FFieldCoordinates::FromUnreal(const FVector& UnrealCm)
{
	return FVector(UnrealCm.X, -UnrealCm.Y, UnrealCm.Z) / UnrealUnitsPerMeter;
}

FVector FFieldCoordinates::DirectionToUnreal(const FVector& FieldDirection)
{
	return FVector(FieldDirection.X, -FieldDirection.Y, FieldDirection.Z);
}

FVector FFieldCoordinates::DirectionFromUnreal(const FVector& UnrealDirection)
{
	return FVector(UnrealDirection.X, -UnrealDirection.Y, UnrealDirection.Z);
}

FVector FFieldCoordinates::VelocityToUnreal(const FVector& FieldVelocityMps)
{
	return DirectionToUnreal(FieldVelocityMps) * UnrealUnitsPerMeter;
}

FVector FFieldCoordinates::VelocityFromUnreal(const FVector& UnrealVelocityCmps)
{
	return DirectionFromUnreal(UnrealVelocityCmps) / UnrealUnitsPerMeter;
}

double FFieldCoordinates::HeadingToUnrealYaw(double HeadingRadians)
{
	return FRotator::NormalizeAxis(-FMath::RadiansToDegrees(HeadingRadians));
}

double FFieldCoordinates::UnrealYawToHeading(double YawDegrees)
{
	return FMath::UnwindRadians(FMath::DegreesToRadians(-YawDegrees));
}

FVector FFieldCoordinates::FieldCenterMeters()
{
	return FVector(FieldLengthMeters * 0.5, FieldWidthMeters * 0.5, 0.0);
}
