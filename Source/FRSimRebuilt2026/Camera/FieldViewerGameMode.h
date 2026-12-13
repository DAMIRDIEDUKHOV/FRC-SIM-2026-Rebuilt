// FRC REBUILT 2026 Simulator

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "FieldViewerGameMode.generated.h"

/**
 * V1 game mode: no robots or rules yet, just the field viewer camera and its HUD.
 * Set as the project's default game mode (Config/DefaultEngine.ini). Later versions
 * replace it with the match game mode.
 */
UCLASS()
class FRSIMREBUILT2026_API AFieldViewerGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AFieldViewerGameMode();
};
