// FRC REBUILT 2026 Simulator

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "FieldCoordinates.generated.h"

/**
 * Converts between the engineering frame and Unreal world space.
 *
 * Engineering frame: WPILib field coordinates. Meters, right-handed, Z up.
 *   Origin is the blue alliance wall, at the right-hand corner as seen from
 *   the blue driver stations. +X points toward the red alliance wall, +Y to
 *   the left of a blue driver, +Z up. A heading is CCW-positive from +X, in
 *   radians.
 *
 * Unreal frame: centimeters, left-handed, Z up.
 *   UE = (X * 100, -Y * 100, Z * 100). UE yaw (degrees, clockwise seen from
 *   above) = -heading.
 *
 * All simulation code works in the engineering frame and converts only at
 * the boundary with Unreal (actor transforms, traces, rendering). Don't
 * scatter conversion factors anywhere else. See Docs/CoordinateSystems.md.
 */
struct FRSIMREBUILT2026_API FFieldCoordinates
{
	/** Unreal units (cm) per meter. */
	static constexpr double UnrealUnitsPerMeter = 100.0;

	/** Field size between the alliance walls and the guardrails (official CAD). */
	static constexpr double FieldLengthMeters = 16.541;
	static constexpr double FieldWidthMeters = 8.069;

	/** Field position (m) to Unreal world position (cm). */
	static FVector ToUnreal(const FVector& FieldMeters);

	/** Unreal world position (cm) to field position (m). */
	static FVector FromUnreal(const FVector& UnrealCm);

	/** Direction or velocity: axis flip only. Velocities get m/s <-> cm/s via the Scaled variants. */
	static FVector DirectionToUnreal(const FVector& FieldDirection);
	static FVector DirectionFromUnreal(const FVector& UnrealDirection);

	/** Field velocity (m/s) to Unreal velocity (cm/s), and back. */
	static FVector VelocityToUnreal(const FVector& FieldVelocityMps);
	static FVector VelocityFromUnreal(const FVector& UnrealVelocityCmps);

	/** Field heading (rad, CCW from +X) to Unreal yaw (deg), and back. The result is normalized to (-180, 180]. */
	static double HeadingToUnrealYaw(double HeadingRadians);
	static double UnrealYawToHeading(double YawDegrees);

	/** Center of the field, in meters. */
	static FVector FieldCenterMeters();
};

/** Blueprint access to FFieldCoordinates. */
UCLASS()
class FRSIMREBUILT2026_API UFieldCoordinatesLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "FRSim|Coordinates", meta = (DisplayName = "Field Meters To Unreal"))
	static FVector FieldToUnreal(const FVector& FieldMeters) { return FFieldCoordinates::ToUnreal(FieldMeters); }

	UFUNCTION(BlueprintPure, Category = "FRSim|Coordinates", meta = (DisplayName = "Unreal To Field Meters"))
	static FVector UnrealToField(const FVector& UnrealCm) { return FFieldCoordinates::FromUnreal(UnrealCm); }

	UFUNCTION(BlueprintPure, Category = "FRSim|Coordinates")
	static double HeadingToUnrealYaw(double HeadingRadians) { return FFieldCoordinates::HeadingToUnrealYaw(HeadingRadians); }

	UFUNCTION(BlueprintPure, Category = "FRSim|Coordinates")
	static double UnrealYawToHeading(double YawDegrees) { return FFieldCoordinates::UnrealYawToHeading(YawDegrees); }

	UFUNCTION(BlueprintPure, Category = "FRSim|Coordinates")
	static FVector FieldCenterMeters() { return FFieldCoordinates::FieldCenterMeters(); }
};
