#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ActionGame_prototypeGameMode.generated.h"

class AActionBossCharacter;

/**
 * Prototype GameMode:
 * Assigns AActionHUD and spawns the Greatsword Knight boss in front of PlayerStart on Server BeginPlay.
 */
UCLASS(abstract)
class AActionGame_prototypeGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AActionGame_prototypeGameMode();

	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prototype|Boss")
	TSubclassOf<AActionBossCharacter> BossClassToSpawn;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prototype|Boss")
	float BossSpawnForwardDistance = 650.f;
};
