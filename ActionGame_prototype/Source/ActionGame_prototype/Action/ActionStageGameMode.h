#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ActionStageGameMode.generated.h"

/**
 * M4 Playable Stage 1 GameMode (Title -> 3-Zone Stage -> 3 Bosses -> Ending).
 * Spawns the Gothic Cathedral Arena and ActionStageManager cleanly on server BeginPlay.
 */
UCLASS(Blueprintable)
class ACTIONGAME_PROTOTYPE_API AActionStageGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AActionStageGameMode();

	virtual void BeginPlay() override;
};
