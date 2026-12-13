// FRC REBUILT 2026 Simulator

#pragma once

#include "CoreMinimal.h"
#include "FieldCameraTypes.generated.h"

/** Spectator/inspection camera modes (keys 1-6, F). */
UENUM(BlueprintType)
enum class EFieldCameraMode : uint8
{
	Free,              // 1: fly with WASD/QE + mouse
	TopDown,           // 2: orthographic plan view, blue left / red right
	Isometric,         // 3: elevated 3/4 view orbiting the field centre
	BlueDriverStation, // 4: driver eye view behind the blue wall (press again: next station)
	RedDriverStation,  // 5: driver eye view behind the red wall (press again: next station)
	Focus              // 6: orbit a field element (6 = next element, F = element under the crosshair)
};

/** A complete camera state in Unreal space. Blends interpolate between two of these. */
USTRUCT(BlueprintType)
struct FFieldCameraPose
{
	GENERATED_BODY()

	/** World location, cm. */
	UPROPERTY(BlueprintReadWrite, Category = "Camera")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite, Category = "Camera")
	FRotator Rotation = FRotator::ZeroRotator;

	/** Horizontal field of view, degrees (perspective). */
	UPROPERTY(BlueprintReadWrite, Category = "Camera")
	float FieldOfView = 70.f;

	/** True = orthographic projection, using OrthoWidth. */
	UPROPERTY(BlueprintReadWrite, Category = "Camera")
	bool bOrthographic = false;

	/** Visible width in orthographic mode, cm. */
	UPROPERTY(BlueprintReadWrite, Category = "Camera")
	float OrthoWidth = 1850.f;
};
