#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CombatGymGameMode.generated.h"

/**
 * Isolated Combat Gym GameMode (GM_CombatGym base).
 * Inherits directly from AGameModeBase so dark cathedral environment & extra boss auto-spawning
 * from the main GameMode are completely bypassed, keeping L_CombatGym a clean 1m-grid laboratory.
 */
UCLASS(Blueprintable)
class ACTIONGAME_PROTOTYPE_API ACombatGymGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACombatGymGameMode();
};
