#pragma once

#include "CoreMinimal.h"
#include "ActionGame_prototypePlayerController.h"
#include "CombatGymPlayerController.generated.h"

class UCombatDebugComponent;

/**
 * Isolated Combat Gym PlayerController (used ONLY by GM_CombatGym / L_CombatGym).
 * Attaches UCombatDebugComponent cleanly without touching the main game PlayerController or Character.
 */
UCLASS(Blueprintable)
class ACTIONGAME_PROTOTYPE_API ACombatGymPlayerController : public AActionGame_prototypePlayerController
{
	GENERATED_BODY()

public:
	ACombatGymPlayerController();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CombatGym")
	TObjectPtr<UCombatDebugComponent> CombatDebugComponent;

protected:
	virtual void BeginPlay() override;
};
