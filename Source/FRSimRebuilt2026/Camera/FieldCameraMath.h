// FRC REBUILT 2026 Simulator

#pragma once

#include "CoreMinimal.h"
#include "Camera/FieldCameraTypes.h"

/**
 * Camera framing and blending maths for the field viewer.
 *
 * Pure functions (no world access) so they are unit-tested in
 * Tests/FieldCameraTests.cpp. Inputs are in field meters (WPILib frame) where
 * that is the natural unit; outputs are Unreal poses (cm, FRotator).
 */
struct FRSIMREBUILT2026_API FFieldCameraMath
{
	/** Driver eye height above the carpet (m). */
	static constexpr double DriverEyeHeightMeters = 1.70;
	/** How far behind the driver-station front the driver's eyes are (m). */
	static constexpr double DriverBehindStationMeters = 0.55;
	/** Driver-station horizontal FOV (deg): roughly human peripheral-free vision. */
	static constexpr float DriverFov = 80.f;
	/** Top-down: visible width (m) including the driver stations, and camera height (m). */
	static constexpr double TopDownWidthMeters = 18.5;
	static constexpr double TopDownHeightMeters = 40.0;
	/** Isometric: horizontal FOV (deg) and pitch (deg, true isometric = 35.264). */
	static constexpr float IsometricFov = 30.f;
	static constexpr double IsometricPitchDeg = -35.264;

	/** Orbit pose: camera at Distance (cm) from Target looking at it with the given yaw/pitch (deg). */
	static FFieldCameraPose OrbitPose(const FVector& TargetUe, double YawDeg, double PitchDeg, double DistanceCm, float Fov);

	/** Orthographic plan view of the whole field, blue wall on the left of the screen, red on the right. */
	static FFieldCameraPose TopDownPose();

	/** Default isometric yaw (deg): looking from the blue / scoring-table corner toward the far red corner. */
	static double IsometricDefaultYaw();

	/** Distance (cm) at which the isometric view frames the full field at IsometricFov. */
	static double IsometricDistanceCm();

	/**
	 * Driver eye view for a driver station whose footprint is StationMin..StationMax (field m).
	 * Blue drivers stand at -X behind their station looking toward +X; red the mirror image.
	 */
	static FFieldCameraPose DriverStationPose(bool bBlue, const FVector& StationMinMeters, const FVector& StationMaxMeters);

	/** Distance (cm) that fits a sphere of RadiusCm fully in a view with horizontal FOV Fov at aspect AspectRatio (w/h). */
	static double FitDistanceCm(double RadiusCm, float Fov, float AspectRatio);

	/** Smooth ease-in/out (cubic smoothstep), clamped to 0..1. */
	static float Ease(float Alpha);

	/**
	 * Blend two poses. Location lerps, rotation slerps (shortest path), FOV and ortho width lerp.
	 * The projection switches at the end (to ortho) or the start (from ortho), so the blend itself
	 * always runs in perspective.
	 */
	static FFieldCameraPose Blend(const FFieldCameraPose& From, const FFieldCameraPose& To, float Alpha);
};
