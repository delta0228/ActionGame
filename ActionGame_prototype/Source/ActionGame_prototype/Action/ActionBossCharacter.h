#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "Action/ActionCombatData.h"
#include "ActionBossCharacter.generated.h"

class UActionAbilitySystemComponent;
class UActionAttributeSet;
class UStaticMeshComponent;
class UPointLightComponent;
class UAnimMontage;
class UAnimSequence;
class USoundBase;
class UParticleSystem;
class UActionHD2DSpriteComponent;
class UActionPhysicalHitComponent;
class AActionGame_prototypeCharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnActionBossDefeated, AActionBossCharacter*, DefeatedBoss);

UENUM(BlueprintType)
enum class EActionBossArchetype : uint8
{
	GreatswordKnight  UMETA(DisplayName = "Greatsword Knight (MVP Boss)"),
	AshenLancer       UMETA(DisplayName = "Ashen Lancer (Long-Reach Mobility Boss)"),
	AbyssalHighPriest UMETA(DisplayName = "Abyssal High Priest (2-Phase Caster/Parry Boss)")
};

UENUM(BlueprintType)
enum class EBossAttackPattern : uint8
{
	None            UMETA(DisplayName = "None"),
	SlowOverhead    UMETA(DisplayName = "Slow Overhead Slam"),
	FastDoubleSlash UMETA(DisplayName = "Fast Double Slash"),
	RedThrust       UMETA(DisplayName = "Unblockable Red Thrust")
};

UENUM(BlueprintType)
enum class EBossActionPhase : uint8
{
	Idle            UMETA(DisplayName = "Idle / Chasing"),
	WindUp          UMETA(DisplayName = "Wind-Up (Telegraph)"),
	Active          UMETA(DisplayName = "Active Strike"),
	Recovery        UMETA(DisplayName = "Recovery"),
	PostureBroken   UMETA(DisplayName = "Posture Broken (Execute!)"),
	BeingExecuted   UMETA(DisplayName = "Being Executed"),
	Dead            UMETA(DisplayName = "Dead")
};

/**
 * First MVP Boss: Greatsword Knight (대검기사)
 * Implements 3 patterns (Slow Overhead, Fast Double Slash, Unblockable Red Thrust),
 * Posture gauge, Stagger, and Server-Authoritative 1-Player Execute Lock.
 */
UCLASS()
class ACTIONGAME_PROTOTYPE_API AActionBossCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AActionBossCharacter();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** True for Boss/Large enemies (E hook zips player to boss); false for small enemies (E hook pulls enemy). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Identity")
	bool bIsBoss = true;

	/** When false, boss holds position without autonomous chasing/attacking (e.g. Combat Gym Zone A Sandbag). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|AI")
	bool bAIEnabled = true;

	/** When true (prototype/gym), boss respawns 6s after death. Set false in Stage Campaign so stage progresses! */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Identity")
	bool bAutoRespawnOnDeath = true;

	/** Fired on Server when this boss reaches 0 HP. */
	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FOnActionBossDefeated OnBossDefeated;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Identity")
	EActionBossArchetype BossArchetype = EActionBossArchetype::GreatswordKnight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Identity")
	FText DisplayName = FText::FromString(TEXT("GREATSWORD KNIGHT"));

	/** Configures Boss stats, scale, rim lighting, and Phase 2 behavior cleanly for M4 Boss Archetypes. */
	UFUNCTION(BlueprintCallable, Category = "Combat|Identity")
	void ConfigureBossArchetype(EActionBossArchetype InArchetype);

	/** Phase 0 Data-Driven Boss Archetype & Attack Pattern Table */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Data")
	TObjectPtr<UActionCharacterConfigDataAsset> BossConfigData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Data")
	TObjectPtr<UDataTable> BossPatternTable;

	/** AnimNotify hook for frame-exact strike synchronization (Phase 1). */
	UFUNCTION(BlueprintCallable, Category = "Combat|AnimNotify")
	void Notify_TriggerBossStrike(bool bIsSecondHit);

	/** M1 AnimNotifyState hooks syncing GAS tags (Boss.State.Windup / Active), PlayRate curve, and real sword-socket blade sweep. */
	UFUNCTION(BlueprintCallable, Category = "Combat|AnimNotify")
	void Notify_OnAnimPhaseBegin(FGameplayTag PhaseTag, bool bIsActiveStrikeWindow, bool bIsSecondHit);

	UFUNCTION(BlueprintCallable, Category = "Combat|AnimNotify")
	void Notify_TickActiveBladeSweep(float FrameDeltaTime, bool bIsSecondHit);

	UFUNCTION(BlueprintCallable, Category = "Combat|AnimNotify")
	void Notify_OnAnimPhaseEnd(FGameplayTag PhaseTag, bool bIsActiveStrikeWindow);

	/** Returns the real-time 3D world segment of the greatsword blade (FX_Sword_Bottom -> FX_Sword_BeyondTip). */
	UFUNCTION(BlueprintPure, Category = "Combat|Weapon")
	bool GetSwordBladeSegment(FVector& OutBladeBase, FVector& OutBladeTip) const;

	/** Optional Montage slots so Blueprint/Art team can drop in AM_ assets without touching C++. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	TObjectPtr<UAnimMontage> OverheadMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	TObjectPtr<UAnimMontage> DoubleSlashMontageA;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	TObjectPtr<UAnimMontage> DoubleSlashMontageB;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	TObjectPtr<UAnimMontage> RedThrustMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	TObjectPtr<UAnimMontage> ParriedMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	TObjectPtr<UAnimSequence> StaggerAnimSequence;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	TObjectPtr<UAnimSequence> DeathAnimSequence;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Audio")
	TObjectPtr<USoundBase> RedWarningSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Audio")
	TObjectPtr<USoundBase> SwingSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Audio")
	TObjectPtr<USoundBase> DeathSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|VFX")
	TObjectPtr<UParticleSystem> GroundSmashVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|VFX")
	TObjectPtr<UParticleSystem> SlashSwipeVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|VFX")
	TObjectPtr<UParticleSystem> SparksVFX;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<UActionAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<UActionAttributeSet> AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UPointLightComponent> TelegraphLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UActionHD2DSpriteComponent> HD2DSprite;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Physics")
	TObjectPtr<UActionPhysicalHitComponent> PhysicalHitComp;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Combat|State")
	EBossAttackPattern CurrentPattern = EBossAttackPattern::None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Combat|State")
	EBossActionPhase CurrentPhase = EBossActionPhase::Idle;

	/** Server-authoritative 1-player execution lock. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Combat|State")
	TObjectPtr<AActionGame_prototypeCharacter> ExecutingPlayer = nullptr;

	UFUNCTION(BlueprintPure, Category = "Combat|State")
	bool IsPostureBroken() const { return CurrentPhase == EBossActionPhase::PostureBroken; }

	UFUNCTION(BlueprintPure, Category = "Combat|State")
	bool IsDead() const { return CurrentPhase == EBossActionPhase::Dead; }

	UFUNCTION(BlueprintPure, Category = "Combat|Attributes")
	float GetHealth() const;

	UFUNCTION(BlueprintPure, Category = "Combat|Attributes")
	float GetMaxHealth() const;

	UFUNCTION(BlueprintPure, Category = "Combat|Attributes")
	float GetPosture() const;

	UFUNCTION(BlueprintPure, Category = "Combat|Attributes")
	float GetMaxPosture() const;

	UFUNCTION(BlueprintPure, Category = "Combat|State")
	float GetPostureRecoveryDelayRemaining() const;

	UFUNCTION(BlueprintPure, Category = "Combat|State")
	float GetCurrentStrikeRange() const { return ActivePatternData.StrikeRange; }

	UFUNCTION(BlueprintPure, Category = "Combat|AI")
	bool IsAIEnabled() const { return bAIEnabled; }

	UFUNCTION(BlueprintCallable, Category = "Combat|AI")
	void SetAIEnabled(bool bEnable);

	/** Cancels current boss action/montage and immediately starts the specified pattern (Server-authoritative). */
	UFUNCTION(BlueprintCallable, Category = "Combat|AI")
	void ForceStartPattern(EBossAttackPattern Pattern);

	/** Called by UActionAttributeSet::PostGameplayEffectExecute when a GAS GE modifies Posture (resets decay timer). */
	void Notify_PostureModifiedFromGAS();

	/** Called by UActionAttributeSet::PostGameplayEffectExecute when a GAS GE pushes Posture to 100%. */
	void TriggerPostureBrokenFromGAS();

	/** Resets boss phase, timers, collision, and location back to clean Idle state (HP/Posture handled via GAS GE). */
	UFUNCTION(BlueprintCallable, Category = "Combat|AI")
	void ResetBossCombatState(const FTransform& ResetTransform);

	/** Server-authoritative damage & posture application. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void Server_ApplyCombatHit(AActor* Attacker, float HealthDamage, float PostureDamage, bool bIsDeflectCounter);

	/** Server-authoritative 1-player lock for Execution (F). */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool Server_TryLockExecution(AActionGame_prototypeCharacter* Executor);

	/** Called by player when Resonance (R) is active to pause boss posture decay. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void Server_SetPostureRecoveryPaused(float DurationSeconds);

	/** Multiplayer-safe local hitstop (CustomTimeDilation, never GlobalTimeDilation). */
	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_TriggerLocalHitstop(float Duration, float TimeDilation);

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayTelegraphFX(EBossAttackPattern Pattern, FVector TargetDir);

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlaySecondSlashMontage();

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayStrikeFX(EBossAttackPattern Pattern, FVector StrikeOrigin, FVector StrikeDir);

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayPostureBrokenFX();

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayParriedRecoil(float DamageShown, float PostureShown, bool bWasDeflect);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayDeathState(bool bDeadNow);

protected:
	void UpdateBossAI(float DeltaTime);
	void StartPattern(EBossAttackPattern Pattern);
	void SyncPhaseGameplayTags();
	const FActionBossPatternRow* GetPatternRow(EBossAttackPattern Pattern) const;
	void ExecutePatternStrike(bool bIsSecondHit);
	void EnterPostureBroken();
	void FinishExecution();
	void HandleDeath();
	AActionGame_prototypeCharacter* FindNearestLivingPlayer() const;
	void UpdateSwordVisualPose(float DeltaTime);

	FTimerHandle PhaseTimerHandle;
	FTimerHandle SecondHitTimerHandle;
	FTimerHandle HitstopTimerHandle;

	FActionBossPatternRow ActivePatternData;
	bool bStrikeFiredByNotify = false;
	bool bAnimNotifyStrikeWindowOpen = false;
	bool bSecondHitDispatchedThisPattern = false;
	TSet<TWeakObjectPtr<AActor>> HitPlayersThisSwing;
	float WindUpElapsed = 0.f;
	float PostureDecayRate = 8.f;
	float PostureDecayDelay = 3.5f;
	float LastHitOrDeflectTime = 0.f;
	float PostureRecoveryPausedUntil = 0.f;
	float NextAttackCooldown = 1.8f;
	int32 PatternCycleIndex = 0;

	FRotator TargetSwordPivotRot = FRotator(0.f, 0.f, 0.f);
};
