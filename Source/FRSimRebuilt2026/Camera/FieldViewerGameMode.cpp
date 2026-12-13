// FRC REBUILT 2026 Simulator

#include "Camera/FieldViewerGameMode.h"
#include "Camera/FieldCameraPawn.h"
#include "Camera/FieldCameraHUD.h"

AFieldViewerGameMode::AFieldViewerGameMode()
{
	DefaultPawnClass = AFieldCameraPawn::StaticClass();
	HUDClass = AFieldCameraHUD::StaticClass();
}
