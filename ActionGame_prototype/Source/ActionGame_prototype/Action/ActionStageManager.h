#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ActionGame_prototypeCharacter.h"
#include "ActionStageManager.generated.h"

class AActionEnemyCharacter;
class AActionBossCharacter;
class UActionMenuWidget;

UENUM(BlueprintType)
enum class EActionStagePhase : uint8
{
	Title,
	Zone1_Courtyard,
	Zone2_Cloister,
	Zone3_Sanctum_Knight,
	Zone3_Sanctum_HighPriest,
	Victory,
	Defeat
};

/**
 * M4 Production Stage 1 Campaign Flow Manager (Title -> 3-Zone Stage -> 3 Bosses -> Ending).
 * Orchestrates enemy waves, checkpoint heals, boss encounters, objective HUD, and Victory/Defeat screens.
 */
UCLASS()
class ACTIONGAME_PROTOTYPE_API AActionStageManager : public AActor
{
	GENERATED_BODY()

public:
	AActionStageManager();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Stage")
	void ShowTitle();

	UFUNCTION(BlueprintCallable, Category = "Stage")
	void StartCampaign(EActionPlayerClass ChosenClass, bool bBossRushMode);

protected:
	void ClearActiveEnemiesAndBosses();
	void EnterStagePhase(EActionStagePhase NewPhase);
	void SpawnEnemy(int32 ArchetypeIdx, const FVector& OffsetFromCenter);
	void SpawnBoss(int32 BossArchetypeIdx, const FVector& OffsetFromCenter);
	void UpdateObjectiveHUD();
	void HealPlayersCheckpoint(float HealAmount);

	UFUNCTION()
	void OnTrackedEnemyDefeated(AActionEnemyCharacter* DefeatedEnemy);

	UFUNCTION()
	void OnTrackedBossDefeated(AActionBossCharacter* DefeatedBoss);

	UPROPERTY()
	TObjectPtr<UActionMenuWidget> MenuWidget;

	EActionStagePhase CurrentStagePhase = EActionStagePhase::Title;
	bool bIsBossRush = false;
	float CampaignStartTime = 0.f;
	int32 RemainingTargetsInPhase = 0;

	TArray<TWeakObjectPtr<AActor>> ActiveWaveActors;
};
