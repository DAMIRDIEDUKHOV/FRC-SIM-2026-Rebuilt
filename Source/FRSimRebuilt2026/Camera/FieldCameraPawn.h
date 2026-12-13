// FRC REBUILT 2026 Simulator

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Camera/FieldCameraTypes.h"
#include "Field/FieldTypes.h"
#include "FieldCameraPawn.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UEnhancedInputComponent;

/**
 * Spectator / inspection camera for the field (V1).
 *
 * Keys (built in code; override InputMapping to remap with an asset):
 *   1 Free fly    WASD move, Q/E down/up, mouse look, wheel = speed, Shift = fast
 *   2 Top-down    orthographic plan view; WASD pan, wheel zoom
 *   3 Isometric   3/4 overview orbiting the field centre; mouse orbit, wheel zoom, WASD pan
 *   4 Blue DS     driver eye view; press again for the next station; mouse look, wheel zoom
 *   5 Red DS      same for red
 *   6 Focus       orbit a field element; press again for the next element
 *   F             focus the element under the screen-centre crosshair
 * Every mode change blends smoothly (BlendDuration) from the current view.
 * Framing maths lives in FFieldCameraMath (unit tested).
 */
UCLASS()
class FRSIMREBUILT2026_API AFieldCameraPawn : public APawn
{
	GENERATED_BODY()

public:
	AFieldCameraPawn();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;

	/** Switch mode with a blend. Selecting the current DS or Focus mode again cycles station / element. */
	UFUNCTION(BlueprintCallable, Category = "FRSim|Camera")
	void SelectMode(EFieldCameraMode NewMode);

	/** Focus (orbit) a specific field element. */
	UFUNCTION(BlueprintCallable, Category = "FRSim|Camera")
	void FocusElement(const FFieldElementInfo& Element);

	/** Focus the field element under the screen centre. Returns false if there is none. */
	UFUNCTION(BlueprintCallable, Category = "FRSim|Camera")
	bool FocusUnderCrosshair();

	UFUNCTION(BlueprintPure, Category = "FRSim|Camera")
	EFieldCameraMode GetMode() const { return Mode; }

	UFUNCTION(BlueprintPure, Category = "FRSim|Camera")
	const FFieldCameraPose& GetPose() const { return Pose; }

	/** Human-readable mode, e.g. "Blue DS (Center)" or "Focus: Hub Blue". */
	FString GetModeLabel() const;
	float GetFreeSpeedMps() const { return FreeSpeedMps; }
	bool IsBlending() const { return bBlending; }
	/** Last status line (e.g. "No field element under the crosshair") and the world time it was set. */
	const FString& GetStatusMessage() const { return StatusMessage; }
	double GetStatusTime() const { return StatusTime; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FRSim|Camera")
	float BlendDuration = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FRSim|Camera")
	float FreeSpeedMps = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FRSim|Camera")
	float FastMultiplier = 3.f;

	/** Degrees of rotation per mouse input unit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FRSim|Camera")
	float LookDegreesPerUnit = 0.2f;

	/** Optional: replace the built-in key mapping. Must use the actions below if set. */
	UPROPERTY(EditAnywhere, Category = "FRSim|Camera|Input")
	TObjectPtr<UInputMappingContext> InputMapping;

	UPROPERTY(EditAnywhere, Category = "FRSim|Camera|Input")
	TObjectPtr<UInputAction> MoveAction;      // Axis3D: X forward, Y right, Z up
	UPROPERTY(EditAnywhere, Category = "FRSim|Camera|Input")
	TObjectPtr<UInputAction> LookAction;      // Axis2D mouse delta
	UPROPERTY(EditAnywhere, Category = "FRSim|Camera|Input")
	TObjectPtr<UInputAction> ZoomAction;      // Axis1D wheel
	UPROPERTY(EditAnywhere, Category = "FRSim|Camera|Input")
	TObjectPtr<UInputAction> FastAction;      // bool
	UPROPERTY(EditAnywhere, Category = "FRSim|Camera|Input")
	TObjectPtr<UInputAction> FocusAction;     // bool (F)
	UPROPERTY(EditAnywhere, Category = "FRSim|Camera|Input")
	TArray<TObjectPtr<UInputAction>> ModeActions; // 6 bools (1-6)

protected:
	virtual void BeginPlay() override;

private:
	void EnsureInput();
	void OnMode1() { SelectMode(EFieldCameraMode::Free); }
	void OnMode2() { SelectMode(EFieldCameraMode::TopDown); }
	void OnMode3() { SelectMode(EFieldCameraMode::Isometric); }
	void OnMode4() { SelectMode(EFieldCameraMode::BlueDriverStation); }
	void OnMode5() { SelectMode(EFieldCameraMode::RedDriverStation); }
	void OnMode6() { SelectMode(EFieldCameraMode::Focus); }
	void OnFocusKey() { FocusUnderCrosshair(); }

	void StartBlend();
	void UpdateFromInput(float DeltaSeconds);
	FFieldCameraPose ComputeTargetPose() const;
	void ApplyPose(const FFieldCameraPose& P);
	void EnterDriverStation(bool bBlue, bool bCycle);
	void BeginOrbit(const FVector& TargetUe, double Yaw, double Pitch, double DistanceCm, float Fov);
	TArray<FFieldElementInfo> FocusCycleList() const;
	float ViewAspect() const;
	void SetStatus(const FString& Message);

	UPROPERTY(VisibleAnywhere, Category = "FRSim|Camera")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "FRSim|Camera")
	TObjectPtr<UCameraComponent> Camera;

	EFieldCameraMode Mode = EFieldCameraMode::Isometric;
	FFieldCameraPose Pose;       // what is displayed
	FFieldCameraPose BlendFrom;
	float BlendElapsed = 0.f;
	bool bBlending = false;

	// Free
	FVector FreeLocation = FVector::ZeroVector;
	double FreeYaw = 0.0, FreePitch = 0.0;

	// Top-down
	FVector2D TopPanCm = FVector2D::ZeroVector;
	float TopOrthoWidth = 1850.f;

	// Orbit (isometric + focus)
	FVector OrbitTarget = FVector::ZeroVector;
	double OrbitYaw = 0.0, OrbitPitch = -30.0, OrbitDistance = 1000.0;
	float OrbitFov = 50.f;
	double OrbitMinDistance = 50.0, OrbitMaxDistance = 6000.0;

	// Driver stations
	int32 BlueStation = 0, RedStation = 0; // 0 Center, 1 FarSide, 2 TableSide
	FFieldCameraPose StationBase;
	double LookYawOffset = 0.0, LookPitchOffset = 0.0;
	float StationFov = 80.f;
	FString StationLabel;

	// Focus
	FFieldElementInfo FocusTarget;
	bool bHasFocusTarget = false;
	int32 FocusCycleIndex = -1;

	FString StatusMessage;
	double StatusTime = -100.0;

	bool bInputBuilt = false;
};
