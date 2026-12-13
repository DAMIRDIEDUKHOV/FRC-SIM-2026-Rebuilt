// FRC REBUILT 2026 Simulator

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "FieldCameraHUD.generated.h"

/**
 * Minimal debug overlay for the field viewer: current camera mode, camera position in
 * field meters (WPILib frame, so it doubles as a live check of FFieldCoordinates), heading,
 * FOV, key help, status messages and a centre crosshair for F-to-focus.
 * Toggle with H.
 */
UCLASS()
class FRSIMREBUILT2026_API AFieldCameraHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FRSim|HUD")
	bool bShowOverlay = true;

protected:
	virtual void BeginPlay() override;

private:
	void ToggleOverlay() { bShowOverlay = !bShowOverlay; }
};
