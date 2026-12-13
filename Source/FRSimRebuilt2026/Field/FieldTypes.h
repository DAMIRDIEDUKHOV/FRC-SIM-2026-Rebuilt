// FRC REBUILT 2026 Simulator

#pragma once

#include "CoreMinimal.h"
#include "FieldTypes.generated.h"

class AActor;

/** Kind of field element. Names must match the "FieldElement.<Name>" actor tags written by Tools/Python/organize_field.py. */
UENUM(BlueprintType)
enum class EFieldElementType : uint8
{
	Unknown,
	Carpet,
	Marking,
	Perimeter,
	Guardrail,
	DriverStation,
	Hub,
	Bump,
	Trench,
	Tower,
	Outpost,
	Depot,
	AprilTag
};

/** Alliance an element belongs to. "None" for shared elements. Matches the "Alliance.<Name>" tags. */
UENUM(BlueprintType)
enum class EFieldAlliance : uint8
{
	None,
	Blue,
	Red
};

/**
 * Field-fixed side. TableSide is y < width/2 (the scoring-table guardrail),
 * FarSide is the opposite guardrail, and Center is used for the middle
 * driver station. Matches the "Side.<Name>" tags.
 */
UENUM(BlueprintType)
enum class EFieldSide : uint8
{
	None,
	TableSide,
	Center,
	FarSide
};

/** One registered field element. Positions and sizes are in field meters. */
USTRUCT(BlueprintType)
struct FRSIMREBUILT2026_API FFieldElementInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Field")
	TObjectPtr<AActor> Actor = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Field")
	EFieldElementType Type = EFieldElementType::Unknown;

	UPROPERTY(BlueprintReadOnly, Category = "Field")
	EFieldAlliance Alliance = EFieldAlliance::None;

	UPROPERTY(BlueprintReadOnly, Category = "Field")
	EFieldSide Side = EFieldSide::None;

	/** AprilTag ID, or 0 if the element isn't a tag. */
	UPROPERTY(BlueprintReadOnly, Category = "Field")
	int32 AprilTagId = 0;

	/** Axis-aligned bounds in field meters (the actor plus its attached children). */
	UPROPERTY(BlueprintReadOnly, Category = "Field")
	FVector MinMeters = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Field")
	FVector MaxMeters = FVector::ZeroVector;

	FVector CenterMeters() const { return (MinMeters + MaxMeters) * 0.5; }
	FVector SizeMeters() const { return MaxMeters - MinMeters; }
};
