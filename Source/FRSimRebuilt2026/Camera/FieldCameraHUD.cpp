// FRC REBUILT 2026 Simulator

#include "Camera/FieldCameraHUD.h"
#include "Camera/FieldCameraPawn.h"
#include "Core/FieldCoordinates.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Components/InputComponent.h"

void AFieldCameraHUD::BeginPlay()
{
	Super::BeginPlay();
	// H toggles the overlay. A plain key binding on the HUD keeps this independent of the
	// camera's Enhanced Input mapping.
	if (APlayerController* Pc = GetOwningPlayerController())
	{
		EnableInput(Pc);
		if (InputComponent)
		{
			InputComponent->BindKey(EKeys::H, IE_Pressed, this, &AFieldCameraHUD::ToggleOverlay);
		}
	}
}

void AFieldCameraHUD::DrawHUD()
{
	Super::DrawHUD();
	const AFieldCameraPawn* Cam = Cast<AFieldCameraPawn>(GetOwningPawn());
	if (!Cam || !Canvas)
	{
		return;
	}

	// Crosshair (what F will focus).
	const float Cx = Canvas->ClipX * 0.5f, Cy = Canvas->ClipY * 0.5f;
	DrawRect(FLinearColor(1, 1, 1, 0.8f), Cx - 8.f, Cy - 1.f, 16.f, 2.f);
	DrawRect(FLinearColor(1, 1, 1, 0.8f), Cx - 1.f, Cy - 8.f, 2.f, 16.f);

	if (!bShowOverlay)
	{
		return;
	}

	const FFieldCameraPose& P = Cam->GetPose();
	const FVector M = FFieldCoordinates::FromUnreal(P.Location);
	const double HeadingDeg = FMath::RadiansToDegrees(FFieldCoordinates::UnrealYawToHeading(P.Rotation.Yaw));

	TArray<FString> Lines;
	Lines.Add(FString::Printf(TEXT("Camera: %s%s"), *Cam->GetModeLabel(), Cam->IsBlending() ? TEXT("  (blending)") : TEXT("")));
	Lines.Add(FString::Printf(TEXT("Field position: x %.2f m  y %.2f m  z %.2f m   heading %.0f deg  pitch %.0f deg"),
		M.X, M.Y, M.Z, HeadingDeg, P.Rotation.Pitch));
	Lines.Add(P.bOrthographic
		? FString::Printf(TEXT("Orthographic, width %.1f m"), P.OrthoWidth / FFieldCoordinates::UnrealUnitsPerMeter)
		: FString::Printf(TEXT("FOV %.0f deg   free-fly speed %.1f m/s"), P.FieldOfView, Cam->GetFreeSpeedMps()));
	Lines.Add(TEXT("1 Free  2 Top  3 Iso  4 Blue DS  5 Red DS  6 Focus next  F focus crosshair  |  WASD QE move, Shift fast, mouse look, wheel speed/zoom  |  H hide"));

	const UWorld* World = GetWorld();
	if (World && World->GetTimeSeconds() - Cam->GetStatusTime() < 3.0 && !Cam->GetStatusMessage().IsEmpty())
	{
		Lines.Add(Cam->GetStatusMessage());
	}

	UFont* Font = GEngine ? GEngine->GetSmallFont() : nullptr;
	const float LineH = 16.f, X = 12.f;
	float Y = 10.f;
	DrawRect(FLinearColor(0, 0, 0, 0.55f), 4.f, 4.f, 980.f, Lines.Num() * LineH + 12.f);
	for (const FString& L : Lines)
	{
		DrawText(L, FLinearColor(0.95f, 0.95f, 0.95f), X, Y, Font, 1.f);
		Y += LineH;
	}
}
