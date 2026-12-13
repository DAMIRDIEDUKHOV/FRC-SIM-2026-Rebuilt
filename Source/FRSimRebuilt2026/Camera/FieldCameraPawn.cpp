// FRC REBUILT 2026 Simulator

#include "Camera/FieldCameraPawn.h"
#include "Camera/FieldCameraMath.h"
#include "Camera/CameraComponent.h"
#include "Core/FieldCoordinates.h"
#include "Field/FieldSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

DEFINE_LOG_CATEGORY_STATIC(LogFRSimCamera, Log, All);

namespace
{
	FString EnumName(EFieldElementType V) { return StaticEnum<EFieldElementType>()->GetNameStringByValue(static_cast<int64>(V)); }
	FString EnumName(EFieldAlliance V) { return StaticEnum<EFieldAlliance>()->GetNameStringByValue(static_cast<int64>(V)); }
	FString EnumName(EFieldSide V) { return StaticEnum<EFieldSide>()->GetNameStringByValue(static_cast<int64>(V)); }

	FString ElementLabel(const FFieldElementInfo& E)
	{
		FString S = EnumName(E.Type);
		if (E.Alliance != EFieldAlliance::None) { S += TEXT(" ") + EnumName(E.Alliance); }
		if (E.Side != EFieldSide::None) { S += TEXT(" ") + EnumName(E.Side); }
		if (E.AprilTagId > 0) { S += FString::Printf(TEXT(" ID %d"), E.AprilTagId); }
		return S;
	}

	UInputAction* MakeAction(UObject* Outer, const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* A = NewObject<UInputAction>(Outer, Name);
		A->ValueType = Type;
		return A;
	}

	/** Map Key to an Axis3D action so that it produces +1/-1 on one axis (0 = X, 1 = Y, 2 = Z). */
	void MapAxisKey(UInputMappingContext* Imc, const UInputAction* Action, const FKey& Key, int32 Axis, bool bNegative)
	{
		FEnhancedActionKeyMapping& M = Imc->MapKey(Action, Key);
		if (Axis != 0)
		{
			UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(Imc);
			Swizzle->Order = Axis == 1 ? EInputAxisSwizzle::YXZ : EInputAxisSwizzle::ZYX;
			M.Modifiers.Add(Swizzle);
		}
		if (bNegative)
		{
			M.Modifiers.Add(NewObject<UInputModifierNegate>(Imc));
		}
	}

	// Driver-station cycle order and nominal footprints (field m) if the registry has none.
	const EFieldSide StationOrder[3] = { EFieldSide::Center, EFieldSide::FarSide, EFieldSide::TableSide };
}

AFieldCameraPawn::AFieldCameraPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationPitch = bUseControllerRotationYaw = bUseControllerRotationRoll = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Root);
	Camera->bUsePawnControlRotation = false;
	Camera->bConstrainAspectRatio = false;
	Camera->SetAutoCalculateOrthoPlanes(true);
}

void AFieldCameraPawn::BeginPlay()
{
	Super::BeginPlay();
	SetActorEnableCollision(false);

	// Start on the isometric overview, without a blend.
	Mode = EFieldCameraMode::Isometric;
	const FVector Centre = FFieldCoordinates::ToUnreal(FVector(FFieldCoordinates::FieldCenterMeters().X, FFieldCoordinates::FieldCenterMeters().Y, 0.3));
	BeginOrbit(Centre, FFieldCameraMath::IsometricDefaultYaw(), FFieldCameraMath::IsometricPitchDeg,
		FFieldCameraMath::IsometricDistanceCm(), FFieldCameraMath::IsometricFov);
	Pose = ComputeTargetPose();
	bBlending = false;
	ApplyPose(Pose);
}

// ---------------------------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------------------------

void AFieldCameraPawn::EnsureInput()
{
	if (bInputBuilt)
	{
		return;
	}
	bInputBuilt = true;
	if (InputMapping)
	{
		return; // a designer-provided mapping and actions
	}

	MoveAction = MakeAction(this, TEXT("IA_FieldCam_Move"), EInputActionValueType::Axis3D);
	LookAction = MakeAction(this, TEXT("IA_FieldCam_Look"), EInputActionValueType::Axis2D);
	ZoomAction = MakeAction(this, TEXT("IA_FieldCam_Zoom"), EInputActionValueType::Axis1D);
	FastAction = MakeAction(this, TEXT("IA_FieldCam_Fast"), EInputActionValueType::Boolean);
	FocusAction = MakeAction(this, TEXT("IA_FieldCam_Focus"), EInputActionValueType::Boolean);
	ModeActions.Reset();
	for (int32 i = 1; i <= 6; ++i)
	{
		ModeActions.Add(MakeAction(this, *FString::Printf(TEXT("IA_FieldCam_Mode%d"), i), EInputActionValueType::Boolean));
	}

	UInputMappingContext* Imc = NewObject<UInputMappingContext>(this, TEXT("IMC_FieldCamera"));
	MapAxisKey(Imc, MoveAction, EKeys::W, 0, false);
	MapAxisKey(Imc, MoveAction, EKeys::S, 0, true);
	MapAxisKey(Imc, MoveAction, EKeys::D, 1, false);
	MapAxisKey(Imc, MoveAction, EKeys::A, 1, true);
	MapAxisKey(Imc, MoveAction, EKeys::E, 2, false);
	MapAxisKey(Imc, MoveAction, EKeys::Q, 2, true);
	Imc->MapKey(LookAction, EKeys::Mouse2D);
	Imc->MapKey(ZoomAction, EKeys::MouseWheelAxis);
	Imc->MapKey(FastAction, EKeys::LeftShift);
	Imc->MapKey(FocusAction, EKeys::F);
	const FKey ModeKeys[6] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six };
	for (int32 i = 0; i < 6; ++i)
	{
		Imc->MapKey(ModeActions[i], ModeKeys[i]);
	}
	InputMapping = Imc;
}

void AFieldCameraPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	EnsureInput();

	UEnhancedInputComponent* Eic = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Eic)
	{
		UE_LOG(LogFRSimCamera, Error, TEXT("Field camera needs the Enhanced Input component (Config/DefaultInput.ini)."));
		return;
	}
	// Continuous inputs are polled in Tick.
	Eic->BindActionValue(MoveAction);
	Eic->BindActionValue(LookAction);
	Eic->BindActionValue(ZoomAction);
	Eic->BindActionValue(FastAction);

	Eic->BindAction(FocusAction, ETriggerEvent::Started, this, &AFieldCameraPawn::OnFocusKey);
	if (ModeActions.Num() >= 6)
	{
		Eic->BindAction(ModeActions[0], ETriggerEvent::Started, this, &AFieldCameraPawn::OnMode1);
		Eic->BindAction(ModeActions[1], ETriggerEvent::Started, this, &AFieldCameraPawn::OnMode2);
		Eic->BindAction(ModeActions[2], ETriggerEvent::Started, this, &AFieldCameraPawn::OnMode3);
		Eic->BindAction(ModeActions[3], ETriggerEvent::Started, this, &AFieldCameraPawn::OnMode4);
		Eic->BindAction(ModeActions[4], ETriggerEvent::Started, this, &AFieldCameraPawn::OnMode5);
		Eic->BindAction(ModeActions[5], ETriggerEvent::Started, this, &AFieldCameraPawn::OnMode6);
	}
}

void AFieldCameraPawn::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();
	EnsureInput();
	if (APlayerController* Pc = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Pc->GetLocalPlayer()))
		{
			Sub->AddMappingContext(InputMapping, 0);
		}
		Pc->SetInputMode(FInputModeGameOnly());
		Pc->SetShowMouseCursor(false);
	}
}

// ---------------------------------------------------------------------------------------------
// Modes
// ---------------------------------------------------------------------------------------------

void AFieldCameraPawn::StartBlend()
{
	BlendFrom = Pose;
	BlendElapsed = 0.f;
	bBlending = BlendDuration > KINDA_SMALL_NUMBER;
}

void AFieldCameraPawn::BeginOrbit(const FVector& TargetUe, double Yaw, double Pitch, double DistanceCm, float Fov)
{
	OrbitTarget = TargetUe;
	OrbitYaw = Yaw;
	OrbitPitch = Pitch;
	OrbitDistance = DistanceCm;
	OrbitFov = Fov;
	OrbitMinDistance = FMath::Max(30.0, DistanceCm * 0.25);
	OrbitMaxDistance = FMath::Max(DistanceCm * 3.0, 1000.0);
}

void AFieldCameraPawn::SelectMode(EFieldCameraMode NewMode)
{
	const bool bSame = NewMode == Mode;
	switch (NewMode)
	{
	case EFieldCameraMode::Free:
		FreeLocation = Pose.Location;
		FreeYaw = Pose.Rotation.Yaw;
		FreePitch = FMath::Clamp(Pose.Rotation.Pitch, -89.0, 89.0);
		break;

	case EFieldCameraMode::TopDown:
		TopPanCm = FVector2D::ZeroVector;
		TopOrthoWidth = FFieldCameraMath::TopDownWidthMeters * FFieldCoordinates::UnrealUnitsPerMeter;
		break;

	case EFieldCameraMode::Isometric:
	{
		const FVector C = FFieldCoordinates::FieldCenterMeters();
		BeginOrbit(FFieldCoordinates::ToUnreal(FVector(C.X, C.Y, 0.3)), FFieldCameraMath::IsometricDefaultYaw(),
			FFieldCameraMath::IsometricPitchDeg, FFieldCameraMath::IsometricDistanceCm(), FFieldCameraMath::IsometricFov);
		break;
	}

	case EFieldCameraMode::BlueDriverStation:
	case EFieldCameraMode::RedDriverStation:
		EnterDriverStation(NewMode == EFieldCameraMode::BlueDriverStation, bSame);
		break;

	case EFieldCameraMode::Focus:
	{
		const TArray<FFieldElementInfo> List = FocusCycleList();
		if (List.Num() == 0)
		{
			SetStatus(TEXT("No field elements registered (check the level's FieldElement tags)."));
			return;
		}
		if (bSame || !bHasFocusTarget)
		{
			FocusCycleIndex = (FocusCycleIndex + 1) % List.Num();
			FocusElement(List[FocusCycleIndex]);
		}
		else
		{
			FocusElement(FocusTarget);
		}
		return; // FocusElement sets the mode and starts the blend
	}
	}

	Mode = NewMode;
	StartBlend();
}

void AFieldCameraPawn::EnterDriverStation(bool bBlue, bool bCycle)
{
	int32& Index = bBlue ? BlueStation : RedStation;
	if (bCycle)
	{
		Index = (Index + 1) % 3;
	}
	const EFieldSide Side = StationOrder[Index];

	FVector Min, Max;
	FFieldElementInfo E;
	UFieldSubsystem* Field = GetWorld() ? GetWorld()->GetSubsystem<UFieldSubsystem>() : nullptr;
	if (Field && Field->FindElement(EFieldElementType::DriverStation, bBlue ? EFieldAlliance::Blue : EFieldAlliance::Red, Side, E))
	{
		Min = E.MinMeters;
		Max = E.MaxMeters;
	}
	else
	{
		// Nominal: a third of the wall each, 0.38 m deep behind the wall.
		const double W = FFieldCoordinates::FieldWidthMeters / 3.0;
		const int32 Slot = Side == EFieldSide::TableSide ? 0 : (Side == EFieldSide::Center ? 1 : 2);
		const double Y0 = Slot * W; // the scoring-table side is low Y for both alliances
		const double X0 = bBlue ? -0.38 : FFieldCoordinates::FieldLengthMeters;
		Min = FVector(X0, Y0, 0.0);
		Max = FVector(X0 + 0.38, Y0 + W, 2.0);
		SetStatus(TEXT("Driver station not in the registry; using a nominal position."));
	}
	StationBase = FFieldCameraMath::DriverStationPose(bBlue, Min, Max);
	LookYawOffset = LookPitchOffset = 0.0;
	StationFov = FFieldCameraMath::DriverFov;
	StationLabel = EnumName(Side);
}

TArray<FFieldElementInfo> AFieldCameraPawn::FocusCycleList() const
{
	TArray<FFieldElementInfo> List;
	if (const UFieldSubsystem* Field = GetWorld() ? GetWorld()->GetSubsystem<UFieldSubsystem>() : nullptr)
	{
		const EFieldElementType Order[] = { EFieldElementType::Hub, EFieldElementType::Tower, EFieldElementType::Outpost,
			EFieldElementType::Depot, EFieldElementType::Trench, EFieldElementType::Bump };
		for (EFieldElementType T : Order)
		{
			TArray<FFieldElementInfo> Of = Field->FindElements(T);
			Of.Sort([](const FFieldElementInfo& A, const FFieldElementInfo& B)
			{
				return A.Alliance != B.Alliance ? A.Alliance < B.Alliance : A.Side < B.Side;
			});
			List.Append(Of);
		}
	}
	return List;
}

void AFieldCameraPawn::FocusElement(const FFieldElementInfo& Element)
{
	const FVector CentreUe = FFieldCoordinates::ToUnreal(Element.CenterMeters());
	const double RadiusCm = FMath::Max(0.5 * Element.SizeMeters().Size() * FFieldCoordinates::UnrealUnitsPerMeter, 10.0);
	const float Fov = 50.f;
	const double Distance = FMath::Max(FFieldCameraMath::FitDistanceCm(RadiusCm, Fov, ViewAspect()) * 1.05, 60.0);

	// Keep looking from roughly where the camera already is, so the blend feels natural.
	FVector Dir = CentreUe - Pose.Location;
	Dir.Z = 0.0;
	const double Yaw = Dir.IsNearlyZero() ? OrbitYaw : Dir.Rotation().Yaw;

	BeginOrbit(CentreUe, Yaw, -25.0, Distance, Fov);
	FocusTarget = Element;
	bHasFocusTarget = true;
	Mode = EFieldCameraMode::Focus;
	StartBlend();
	SetStatus(TEXT("Focus: ") + ElementLabel(Element));
}

bool AFieldCameraPawn::FocusUnderCrosshair()
{
	UWorld* World = GetWorld();
	UFieldSubsystem* Field = World ? World->GetSubsystem<UFieldSubsystem>() : nullptr;
	if (!Field)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(FieldCameraFocus), /*bTraceComplex*/ true, this);
	FHitResult Hit;
	const FVector Start = Pose.Location;
	const FVector End = Start + Pose.Rotation.Vector() * 10000.0; // 100 m
	FFieldElementInfo E;
	if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params) && Field->FindElementForActor(Hit.GetActor(), E))
	{
		FocusElement(E);
		return true;
	}
	SetStatus(TEXT("No field element under the crosshair"));
	return false;
}

// ---------------------------------------------------------------------------------------------
// Per frame
// ---------------------------------------------------------------------------------------------

void AFieldCameraPawn::UpdateFromInput(float DeltaSeconds)
{
	const UEnhancedInputComponent* Eic = Cast<UEnhancedInputComponent>(InputComponent);
	if (!Eic)
	{
		return;
	}
	const FVector Move = Eic->GetBoundActionValue(MoveAction).Get<FVector>().GetClampedToMaxSize(1.0);
	const FVector2D Look = Eic->GetBoundActionValue(LookAction).Get<FVector2D>() * LookDegreesPerUnit;
	const float Zoom = Eic->GetBoundActionValue(ZoomAction).Get<float>();
	const bool bFast = Eic->GetBoundActionValue(FastAction).Get<bool>();
	const double Boost = bFast ? FastMultiplier : 1.0;

	switch (Mode)
	{
	case EFieldCameraMode::Free:
	{
		FreeYaw += Look.X;
		FreePitch = FMath::Clamp(FreePitch + Look.Y, -89.0, 89.0);
		if (Zoom != 0.f)
		{
			FreeSpeedMps = FMath::Clamp(FreeSpeedMps * FMath::Pow(1.25f, Zoom), 0.25f, 30.f);
		}
		const FRotator View(FreePitch, FreeYaw, 0.0);
		const FVector Velocity = (View.Vector() * Move.X + FRotationMatrix(View).GetScaledAxis(EAxis::Y) * Move.Y + FVector::UpVector * Move.Z)
			* (FreeSpeedMps * FFieldCoordinates::UnrealUnitsPerMeter * Boost);
		FreeLocation += Velocity * DeltaSeconds;
		break;
	}

	case EFieldCameraMode::TopDown:
	{
		if (Zoom != 0.f)
		{
			TopOrthoWidth = FMath::Clamp(TopOrthoWidth * FMath::Pow(0.88f, Zoom), 200.f, 4000.f);
		}
		// Screen up = field +Y = Unreal -Y; screen right = Unreal +X.
		const double Speed = TopOrthoWidth * 0.6 * Boost;
		TopPanCm += FVector2D(Move.Y, -Move.X) * (Speed * DeltaSeconds);
		break;
	}

	case EFieldCameraMode::Isometric:
	case EFieldCameraMode::Focus:
	{
		OrbitYaw += Look.X;
		OrbitPitch = FMath::Clamp(OrbitPitch + Look.Y, -89.0, 10.0);
		if (Zoom != 0.f)
		{
			OrbitDistance = FMath::Clamp(OrbitDistance * FMath::Pow(0.88, (double)Zoom), OrbitMinDistance, OrbitMaxDistance);
		}
		const FRotator Flat(0.0, OrbitYaw, 0.0);
		const double Speed = OrbitDistance * 0.6 * Boost;
		OrbitTarget += (Flat.Vector() * Move.X + FRotationMatrix(Flat).GetScaledAxis(EAxis::Y) * Move.Y + FVector::UpVector * Move.Z)
			* (Speed * DeltaSeconds);
		break;
	}

	case EFieldCameraMode::BlueDriverStation:
	case EFieldCameraMode::RedDriverStation:
		// Drivers stay put: mouse turns the head, wheel zooms like binoculars.
		LookYawOffset = FMath::Clamp(LookYawOffset + Look.X, -100.0, 100.0);
		LookPitchOffset = FMath::Clamp(LookPitchOffset + Look.Y, -60.0, 60.0);
		if (Zoom != 0.f)
		{
			StationFov = FMath::Clamp(StationFov * FMath::Pow(0.9f, Zoom), 20.f, 100.f);
		}
		break;
	}
}

FFieldCameraPose AFieldCameraPawn::ComputeTargetPose() const
{
	switch (Mode)
	{
	case EFieldCameraMode::Free:
	{
		FFieldCameraPose P;
		P.Location = FreeLocation;
		P.Rotation = FRotator(FreePitch, FreeYaw, 0.0);
		P.FieldOfView = 70.f;
		return P;
	}
	case EFieldCameraMode::TopDown:
	{
		FFieldCameraPose P = FFieldCameraMath::TopDownPose();
		P.Location += FVector(TopPanCm.X, TopPanCm.Y, 0.0);
		P.OrthoWidth = TopOrthoWidth;
		const double HeightCm = FFieldCameraMath::TopDownHeightMeters * FFieldCoordinates::UnrealUnitsPerMeter;
		P.FieldOfView = 2.0 * FMath::RadiansToDegrees(FMath::Atan(TopOrthoWidth * 0.5 / HeightCm));
		return P;
	}
	case EFieldCameraMode::Isometric:
	case EFieldCameraMode::Focus:
		return FFieldCameraMath::OrbitPose(OrbitTarget, OrbitYaw, OrbitPitch, OrbitDistance, OrbitFov);

	case EFieldCameraMode::BlueDriverStation:
	case EFieldCameraMode::RedDriverStation:
	{
		FFieldCameraPose P = StationBase;
		P.Rotation = FRotator(FMath::Clamp(StationBase.Rotation.Pitch + LookPitchOffset, -89.0, 89.0),
			StationBase.Rotation.Yaw + LookYawOffset, 0.0);
		P.FieldOfView = StationFov;
		return P;
	}
	}
	return Pose;
}

void AFieldCameraPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateFromInput(DeltaSeconds);

	const FFieldCameraPose Target = ComputeTargetPose();
	if (bBlending)
	{
		BlendElapsed += DeltaSeconds;
		const float Alpha = BlendElapsed / BlendDuration;
		Pose = FFieldCameraMath::Blend(BlendFrom, Target, FFieldCameraMath::Ease(Alpha));
		if (Alpha >= 1.f)
		{
			bBlending = false;
			Pose = Target;
		}
	}
	else
	{
		Pose = Target;
	}
	ApplyPose(Pose);
}

void AFieldCameraPawn::ApplyPose(const FFieldCameraPose& P)
{
	SetActorLocationAndRotation(P.Location, P.Rotation);
	Camera->SetFieldOfView(P.FieldOfView);
	Camera->SetProjectionMode(P.bOrthographic ? ECameraProjectionMode::Orthographic : ECameraProjectionMode::Perspective);
	Camera->SetOrthoWidth(P.OrthoWidth);
}

// ---------------------------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------------------------

float AFieldCameraPawn::ViewAspect() const
{
	if (GEngine && GEngine->GameViewport)
	{
		FVector2D Size;
		GEngine->GameViewport->GetViewportSize(Size);
		if (Size.Y > 1.0)
		{
			return Size.X / Size.Y;
		}
	}
	return 16.f / 9.f;
}

void AFieldCameraPawn::SetStatus(const FString& Message)
{
	StatusMessage = Message;
	StatusTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	UE_LOG(LogFRSimCamera, Log, TEXT("%s"), *Message);
}

FString AFieldCameraPawn::GetModeLabel() const
{
	switch (Mode)
	{
	case EFieldCameraMode::Free:              return TEXT("1 Free fly");
	case EFieldCameraMode::TopDown:           return TEXT("2 Top-down (orthographic)");
	case EFieldCameraMode::Isometric:         return TEXT("3 Isometric");
	case EFieldCameraMode::BlueDriverStation: return FString::Printf(TEXT("4 Blue driver station (%s)"), *StationLabel);
	case EFieldCameraMode::RedDriverStation:  return FString::Printf(TEXT("5 Red driver station (%s)"), *StationLabel);
	case EFieldCameraMode::Focus:             return TEXT("6 Focus: ") + (bHasFocusTarget ? ElementLabel(FocusTarget) : FString(TEXT("-")));
	}
	return FString();
}
