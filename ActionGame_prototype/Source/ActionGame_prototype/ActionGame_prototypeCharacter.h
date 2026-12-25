#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "Action/ActionCombatData.h"
#include "Logging/LogMacros.h"
#include "ActionGame_prototypeCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UStaticMeshComponent;
class UPointLightComponent;
class USoundBase;
class UAnimMontage;
class UParticleSystem;
class USkeletalMesh;
class UAnimInstance;
class UActionAbilitySystemComponent;
class UActionAttributeSet;
class UActionHD2DSpriteComponent;
class UActionPhysicalHitComponent;
class AActionBossCharacter;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnActionParryEvaluated, bool, bSuccess, float, OffsetSeconds, FVector, WorldLocation);

UENUM(BlueprintType)
enum class EActionPlayerClass : uint8
{
	Executioner     UMETA(DisplayName = "Executioner (Balanced Parry/Rush)"),
	AbyssalHunter   UMETA(DisplayName = "Abyssal Hunter (High-Speed Evasion)"),
	CovenantPriest  UMETA(DisplayName = "Covenant Priest (Support / SoulMark)")
};

UENUM(BlueprintType)
enum class EBufferedCombatInput : uint8
{
	None,
	Attack,
	Deflect,
	QuickStep,
	ShadowRush,
	AbyssalHook,
	Resonance,
	Execute
};

/**
 * Executioner (집행자) MVP Player Character
 * - Fixed Isometric / Quarter-View Camera (Third-Person template base)
 * - GAS (ASC + Replicated HP/Posture/Soul AttributeSet + 7 Abilities)
 * - Input Buffering (0.18s), Asymmetric Cancel (Attack -> Deflect/Step anytime), Cursor Rotation Assist
 * - Local Predicted Deflect/Step + Server Authority Damage/Posture/Execute Lock + Downed/2s Ally Revive
 */
UCLASS(abstract)
class AActionGame_prototypeCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

	/** Fixed Isometric Camera Boom */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

protected:
	/** Jump Input Action (repurposed to Space = QuickStep per GAME_SPEC) */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* JumpAction;

	/** Move Input Action (WASD) */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseLookAction;

public:
	AActionGame_prototypeCharacter();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;

	// --- Phase 0 / M4: Data-Driven Character Config, Class & Telemetry ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Combat|Class")
	EActionPlayerClass PlayerClass = EActionPlayerClass::Executioner;

	UFUNCTION(BlueprintCallable, Category = "Combat|Class")
	void SetPlayerClass(EActionPlayerClass NewClass);

	UFUNCTION(BlueprintPure, Category = "Combat|Class")
	FString GetPlayerClassDisplayName() const;

	UPROPERTY(BlueprintReadOnly, Category = "Combat|Stats")
	int32 TotalPerfectDeflects = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Combat|Stats")
	int32 TotalExecutions = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Data")
	TObjectPtr<UActionCharacterConfigDataAsset> CharacterConfigData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Data")
	TObjectPtr<UDataTable> SkillDataTable;

	/** Helper to fetch a skill row by RowName from DT_PlayerSkills. */
	const FActionSkillDataRow* GetSkillData(FName SkillRowName) const;

	/** AnimNotifyState hook for exact active melee window synchronization (Phase 1). */
	UFUNCTION(BlueprintCallable, Category = "Combat|AnimNotify")
	void Notify_SetAttackActiveWindow(bool bActive);

	// --- GAS Components ---
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<UActionAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<UActionAttributeSet> AttributeSet;

	// --- AAA Paragon Kwang Mesh, AnimBP & VFX ---
	UPROPERTY()
	TObjectPtr<USkeletalMesh> KwangSkeletalMesh;

	UPROPERTY()
	TSubclassOf<UAnimInstance> KwangAnimBPClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UPointLightComponent> CombatFlashLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UPointLightComponent> CharacterRimLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UActionHD2DSpriteComponent> HD2DSprite;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Physics")
	TObjectPtr<UActionPhysicalHitComponent> PhysicalHitComp;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|VFX")
	TObjectPtr<UParticleSystem> DeflectSparksVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|VFX")
	TObjectPtr<UParticleSystem> PrimaryImpactVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|VFX")
	TObjectPtr<UParticleSystem> QuickStepAfterimageVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|VFX")
	TObjectPtr<UParticleSystem> ShadowRushBurstVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|VFX")
	TObjectPtr<UParticleSystem> HookLightningVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|VFX")
	TObjectPtr<UParticleSystem> ResonanceUltVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|VFX")
	TObjectPtr<UParticleSystem> ExecuteSmashVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	TObjectPtr<UAnimMontage> ShadowRushMontage;

	// --- Optional Blueprint Montage & Sound Layering Slots ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	TArray<TObjectPtr<UAnimMontage>> AttackComboMontages;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	TObjectPtr<UAnimMontage> DeflectMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	TObjectPtr<UAnimMontage> QuickStepMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	TObjectPtr<UAnimMontage> ExecuteMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	TObjectPtr<UAnimMontage> HitReactMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Audio")
	TObjectPtr<USoundBase> DeflectMetalHighSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Audio")
	TObjectPtr<USoundBase> DeflectImpactLowSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Audio")
	TObjectPtr<USoundBase> SwingSound;

	// --- Replicated Combat States (for HUD & Multiplayer Sync) ---
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Combat|State")
	bool bIsDeflecting = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Combat|State")
	bool bIsGuarding = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Combat|State")
	bool bIsInvulnerable = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Combat|State")
	bool bIsDowned = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Combat|State")
	bool bIsExecuting = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Combat|State")
	bool bIsResonanceActive = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Combat|State")
	bool bPostDeflectEmpowered = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Combat|State")
	int32 ComboStep = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Combat|State")
	float ReviveProgress = 0.f;

	// --- Local HUD Feedback Toast ---
	UPROPERTY(BlueprintReadOnly, Category = "Combat|UI")
	FString LastFeedbackText;

	UPROPERTY(BlueprintReadOnly, Category = "Combat|UI")
	FLinearColor LastFeedbackColor = FLinearColor::White;

	UPROPERTY(BlueprintReadOnly, Category = "Combat|UI")
	float FeedbackExpireTime = 0.f;

	// --- Attribute Getters for HUD/BP ---
	UFUNCTION(BlueprintPure, Category = "Combat|Attributes")
	float GetHealth() const;

	UFUNCTION(BlueprintPure, Category = "Combat|Attributes")
	float GetMaxHealth() const;

	UFUNCTION(BlueprintPure, Category = "Combat|Attributes")
	float GetPosture() const;

	UFUNCTION(BlueprintPure, Category = "Combat|Attributes")
	float GetMaxPosture() const;

	UFUNCTION(BlueprintPure, Category = "Combat|Attributes")
	float GetSoul() const;

	UFUNCTION(BlueprintPure, Category = "Combat|Attributes")
	float GetMaxSoul() const;

	UFUNCTION(BlueprintPure, Category = "Combat|State")
	bool IsDowned() const { return bIsDowned; }

	UFUNCTION(BlueprintPure, Category = "Combat|Cooldown")
	float GetCooldownRemaining(FName SkillName) const;

	// --- Ability Execution Entry Points (called by GAS Abilities) ---
	void PerformBasicAttack();
	void PerformDeflectStart();
	void PerformDeflectRelease();
	void PerformQuickStep();
	void PerformShadowRush();
	void PerformAbyssalHook();
	void PerformResonance();
	void PerformExecuteOrReviveStart();
	void PerformExecuteOrReviveRelease();

	/** Server-authoritative incoming attack resolver (returns true if Perfect Deflected). */
	bool Server_ReceiveEnemyAttack(AActor* Attacker, float HealthDamage, float PostureDamage, bool bUnblockable);

	/** Called by Boss when execution finishes. */
	void Server_OnExecutionFinished();

	/** Called by Resonance (R) on all party members. */
	void Server_ApplyResonanceBuff(float Duration);

	/** Show floating HUD feedback locally. */
	void ShowFeedback(const FString& Text, const FLinearColor& Color, float Duration = 1.2f);

	/** Event fired whenever an enemy attack resolves against Deflect/Guard/Hit (used by UI / Combat Gym telemetry without coupling). */
	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FOnActionParryEvaluated OnParryEvaluated;

	/** Resets combat runtime timers/flags/transform cleanly (Attribute/Tag reset handled via GAS GameplayEffect). */
	UFUNCTION(BlueprintCallable, Category = "Combat|State")
	void ResetPlayerCombatState(const FTransform& ResetTransform);

	/** Directional camera shake (0.12s, zero isometric motion sickness). */
	void TriggerDirectionalCameraShake(FVector HitDirection, float Intensity);

protected:
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	// Direct key input handlers
	void OnAttackPressed();
	void OnDeflectPressed();
	void OnDeflectReleased();
	void OnQuickStepPressed();
	void OnShadowRushPressed();
	void OnAbyssalHookPressed();
	void OnResonancePressed();
	void OnExecutePressed();
	void OnExecuteReleased();

	void GrantDefaultAbilities();
	void SnapToCursorOrTarget();
	FVector GetAimDirection() const;
	void QueueBufferedInput(EBufferedCombatInput InputType);
	void ProcessBufferedInput();
	void CancelActiveAttack();
	void UpdateSwordVisualPose(float DeltaTime);
	void UpdateCameraShake(float DeltaTime);
	void UpdateAllyRevive(float DeltaTime);
	void UpdateDemoAutoPlay(float DeltaTime);
	void PlayLayeredDeflectSound(FVector Location);
	void FlashCombatLight(const FLinearColor& Color, float Intensity);

	// --- Server RPCs (Server Authority) ---
	UFUNCTION(Server, Reliable)
	void Server_PerformAttack(FVector AimDir, int32 InComboStep);

	UFUNCTION(Server, Reliable)
	void Server_SetDeflectState(bool bStartGuard);

	UFUNCTION(Server, Reliable)
	void Server_PerformQuickStep(FVector StepDir);

	UFUNCTION(Server, Reliable)
	void Server_PerformShadowRush(FVector AimDir);

	UFUNCTION(Server, Reliable)
	void Server_PerformAbyssalHook(FVector AimDir);

	UFUNCTION(Server, Reliable)
	void Server_PerformResonance();

	UFUNCTION(Server, Reliable)
	void Server_TryExecute();

	UFUNCTION(Server, Reliable)
	void Server_SetReviving(bool bStartReviving);

	// --- Multicast FX / Hitstop ---
	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_TriggerLocalHitstop(float Duration, float TimeDilation);

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayCombatFX(FVector Location, FVector Direction, int32 FxType);
	// FxType: 0=NormalSlash, 1=PerfectDeflect, 2=NormalGuard, 3=QuickStep, 4=ShadowRush, 5=AbyssalHook, 6=Resonance, 7=Execute, 8=PlayerHit

	UFUNCTION(Client, Reliable)
	void Client_ShowFeedback(const FString& Text, FLinearColor Color);

	// Combat timing & state
	bool bAbilitiesGranted = false;
	bool bIsAttacking = false;
	bool bAttackActiveWindow = false;
	bool bHoldingExecuteKey = false;
	float LastAttackTime = -10.f;
	float LastDamageTime = -10.f;
	float DeflectWindowEndTime = -10.f;
	float LastDeflectAttemptTime = -10.f;

	// Input Buffer (0.18s per GAS_AND_NETWORK.md)
	EBufferedCombatInput BufferedInput = EBufferedCombatInput::None;
	float BufferedInputExpireTime = 0.f;

	// Cooldown end timestamps (world time)
	float QuickStepReadyTime = 0.f;
	float ShadowRushReadyTime = 0.f;
	float AbyssalHookReadyTime = 0.f;
	float ResonanceReadyTime = 0.f;

	// Directional camera shake state
	FVector CameraShakeOffset = FVector::ZeroVector;
	FVector CameraShakeDir = FVector::ZeroVector;
	float CameraShakeTimeRemaining = 0.f;
	float CameraShakeDuration = 0.12f;
	float CameraShakeIntensity = 0.f;

	// Timers
	FTimerHandle AttackActiveTimerHandle;
	FTimerHandle AttackRecoveryTimerHandle;
	FTimerHandle DeflectWindowTimerHandle;
	FTimerHandle InvulnTimerHandle;
	FTimerHandle HitstopTimerHandle;
	FTimerHandle ResonanceTimerHandle;
	FTimerHandle EmpoweredTimerHandle;

	FVector LastMoveInputDir = FVector::ForwardVector;
	FRotator TargetSwordRot = FRotator(15.f, 35.f, 0.f);

	// Autonomous Demo Player (enabled ONLY when launched with -DemoAutoPlay)
	bool bDemoAutoPlayEnabled = false;
	float DemoActionCooldown = 0.f;
	float DemoBossWindUpElapsed = 0.f;
	bool bDemoHandledCurrentPattern = false;
	float DemoSecondDeflectTimer = -1.f;
	float DemoStrafeSign = 1.f;

public:
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoLook(float Yaw, float Pitch);

	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }
};
