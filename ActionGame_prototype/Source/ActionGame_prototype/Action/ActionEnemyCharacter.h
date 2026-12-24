#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "ActionEnemyCharacter.generated.h"

class UActionAbilitySystemComponent;
class UActionAttributeSet;
class UActionPhysicalHitComponent;
class UPointLightComponent;
class UAnimMontage;
class UAnimSequence;
class USoundBase;
class UParticleSystem;
class AActionGame_prototypeCharacter;

UENUM(BlueprintType)
enum class EActionEnemyArchetype : uint8
{
	RottenShieldbearer   UMETA(DisplayName = "Rotten Shieldbearer (Melee Parry Training)"),
	BlackironCrossbowman UMETA(DisplayName = "Blackiron Crossbowman (Ranged Bolt Reflect)")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnActionEnemyDefeated, AActionEnemyCharacter*, DefeatedEnemy);

/**
 * M4 Regular MVP Enemy Character (Data-Driven GAS + Posture + F Execute + E Hook Pullable).
 * Supports both Rotten Shieldbearer (melee parry) and Blackiron Crossbowman (deflectable bolt).
 */
UCLASS()
class ACTIONGAME_PROTOTYPE_API AActionEnemyCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AActionEnemyCharacter();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Identity")
	EActionEnemyArchetype Archetype = EActionEnemyArchetype::RottenShieldbearer;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Identity")
	FText DisplayName = FText::FromString(TEXT("ROTTEN SHIELDBEARER"));

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<UActionAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<UActionAttributeSet> AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Physics")
	TObjectPtr<UActionPhysicalHitComponent> PhysicalHitComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UPointLightComponent> TelegraphLight;

	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FOnActionEnemyDefeated OnEnemyDefeated;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Combat|State")
	bool bPostureBroken = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Combat|State")
	bool bDead = false;

	UFUNCTION(BlueprintPure, Category = "Combat|State")
	bool IsPostureBroken() const { return bPostureBroken; }

	UFUNCTION(BlueprintPure, Category = "Combat|State")
	bool IsDead() const { return bDead; }

	/** Configures mesh, stats, and combat behavior cleanly for the chosen archetype. */
	UFUNCTION(BlueprintCallable, Category = "Combat|Identity")
	void ConfigureArchetype(EActionEnemyArchetype InArchetype);

	/** Server-authoritative damage & posture hit handler. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void Server_ApplyCombatHit(AActor* Attacker, float HealthDamage, float PostureDamage, bool bIsDeflectCounter);

	/** Server-authoritative Execution (F) deathblow on posture-broken regular enemy. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool Server_ExecuteEnemy(AActionGame_prototypeCharacter* Executor);

protected:
	void UpdateEnemyAI(float DeltaTime);
	void StartEnemyAttack(AActionGame_prototypeCharacter* Target);
	void ResolveEnemyStrike();
	void EnterPostureBroken();
	void HandleDeath();
	AActionGame_prototypeCharacter* FindNearestLivingPlayer() const;

	UPROPERTY()
	TObjectPtr<UAnimMontage> MeleeAttackMontage;

	UPROPERTY()
	TObjectPtr<UAnimSequence> StaggerSequence;

	UPROPERTY()
	TObjectPtr<UAnimSequence> DeathSequence;

	UPROPERTY()
	TObjectPtr<UParticleSystem> SparksVFX;

	bool bAttacking = false;
	float AttackCooldown = 1.2f;
	float WindUpDuration = 0.72f;
	float PreferredRange = 220.f;
	float HealthDamageVal = 18.f;
	float PostureDamageVal = 18.f;
	FTimerHandle AttackTimerHandle;
	FTimerHandle GroggyTimerHandle;
};
