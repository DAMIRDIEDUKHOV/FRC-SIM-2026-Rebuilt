// FRC REBUILT 2026 Simulator

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Field/FieldTypes.h"
#include "FieldSubsystem.generated.h"

/**
 * Registry of the field elements in the current world.
 *
 * It's built from actor tags (FieldElement.*, Alliance.*, Side.*,
 * AprilTagID.*) that Tools/Python/organize_field.py writes onto the
 * imported CAD, so the tags in the level are the single source of truth.
 * Rules, AI, cameras and robots query elements here instead of by actor
 * name.
 *
 * Console: "Field.List" prints the registry (PIE or game).
 */
UCLASS()
class FRSIMREBUILT2026_API UFieldSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	/** Scan the world's actors and rebuild the registry. Called automatically at BeginPlay. */
	UFUNCTION(BlueprintCallable, Category = "FRSim|Field")
	int32 RebuildRegistry();

	/** All elements of a type. Pass Alliance=None to match any alliance. */
	UFUNCTION(BlueprintCallable, Category = "FRSim|Field")
	TArray<FFieldElementInfo> FindElements(EFieldElementType Type, EFieldAlliance Alliance = EFieldAlliance::None) const;

	/** First element matching type, alliance and side. Side=None matches any side. Returns false if none is found. */
	UFUNCTION(BlueprintCallable, Category = "FRSim|Field")
	bool FindElement(EFieldElementType Type, EFieldAlliance Alliance, EFieldSide Side, FFieldElementInfo& OutElement) const;

	/** The AprilTag with this ID. Returns false if none is found. */
	UFUNCTION(BlueprintCallable, Category = "FRSim|Field")
	bool FindAprilTag(int32 Id, FFieldElementInfo& OutElement) const;

	/** The element an actor belongs to (the actor itself or its nearest tagged attach-parent). Returns false if none. */
	UFUNCTION(BlueprintCallable, Category = "FRSim|Field")
	bool FindElementForActor(const AActor* Actor, FFieldElementInfo& OutElement) const;

	UFUNCTION(BlueprintPure, Category = "FRSim|Field")
	const TArray<FFieldElementInfo>& GetAllElements() const { return Elements; }

	/** Writes the registry to the log. Returns the number of elements. */
	int32 LogRegistry() const;

	/** Parses an actor's tags. Returns false if the actor isn't a field element. Exposed for tests. */
	static bool ParseTags(const TArray<FName>& Tags, FFieldElementInfo& OutInfo);

private:
	UPROPERTY(Transient)
	TArray<FFieldElementInfo> Elements;
};
