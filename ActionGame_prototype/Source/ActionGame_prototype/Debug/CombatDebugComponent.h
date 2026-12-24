#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "CombatDebugComponent.generated.h"

class AActionBossCharacter;
class AActionGame_prototypeCharacter;
class UAbilitySystemComponent;
class UGameplayEffect;
class UInputMappingContext;
class UInputAction;

/**
 * Isolated Combat Gym Debug Component (Docs/05_QA/COMBAT_GYM_SPEC.md).
 * Attach ONLY to the Combat Gym PlayerController (used by GM_CombatGym) so the main game
 * character & levels remain 100% clean and unpolluted.
 *
 * All attribute / state mutations (Posture 90%/100%, GodMode, Full Reset) route strictly
 * through existing GAS AbilitySystemComponent, GameplayEffect, and GameplayTags.
 */
UCLASS(ClassGroup=(CombatGym), meta=(BlueprintSpawnableComponent))
class ACTIONGAME_PROTOTYPE_API UCombatDebugComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCombatDebugComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// =========================================================================
	// Target & Loop Settings (COMBAT_GYM_SPEC.md Section 3.1)
	// =========================================================================

	/** Currently targeted Greatsword Knight boss (auto-finds nearest boss if unset). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatGym|Target")
	TObjectPtr<AActionBossCharacter> TargetBossRef;

	/** Last forced pattern index (1=SlowOverhead, 2=FastDoubleSlash, 3=RedThrust) for Key [4] AutoLoop. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CombatGym|Pattern")
	int32 LastExecutedPatternIndex = 1;

	/** Auto-loop repeat interval in seconds (Key [4]). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatGym|Pattern", meta = (ClampMin = "0.5", ClampMax = "10.0"))
	float AutoLoopInterval = 2.0f;

	/** Whether pattern auto-loop is currently active. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CombatGym|Pattern")
	bool bIsAutoLoopActive = false;

	/** Global slow-motion cycle steps (Key [F2]). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatGym|Time")
	TArray<float> SlomoSteps = { 1.0f, 0.5f, 0.25f };

	/** Toggles on-screen GAS/Posture monitor and weapon hitbox color-coded DrawDebug (Key [F3]). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatGym|Visuals")
	bool bDrawDebugShapes = true;

	// =========================================================================
	// GAS Debug GameplayEffect Classes (assign Blueprint GE_ assets in Editor)
	// =========================================================================

	/**
	 * Instant GameplayEffect that overrides UActionAttributeSet::Posture via SetByCaller tag "Data.Debug.SetPosture".
	 * If left unassigned, a transient GAS GameplayEffect targeting the exact same Attribute is used as safe fallback.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatGym|GAS")
	TSubclassOf<UGameplayEffect> GE_Debug_SetPostureClass;

	/**
	 * Instant GameplayEffect that restores Health (SetByCaller "Data.Debug.SetHealth") and resets Posture to 0.
	 * If left unassigned, a transient GAS GameplayEffect targeting the exact same Attributes is used as safe fallback.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatGym|GAS")
	TSubclassOf<UGameplayEffect> GE_Debug_FullResetClass;

	// =========================================================================
	// Enhanced Input Context & Actions (IMC_CombatGymDebug + 11 IA_Debug_*)
	// =========================================================================

	/** Mapping context injected ONLY when this component initializes in GM_CombatGym (Priority=10). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatGym|Input")
	TObjectPtr<UInputMappingContext> DebugMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatGym|Input")
	int32 DebugMappingPriority = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatGym|Input")
	TObjectPtr<UInputAction> IA_Debug_Pattern1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatGym|Input")
	TObjectPtr<UInputAction> IA_Debug_Pattern2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatGym|Input")
	TObjectPtr<UInputAction> IA_Debug_Pattern3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatGym|Input")
	TObjectPtr<UInputAction> IA_Debug_AutoLoop;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatGym|Input")
	TObjectPtr<UInputAction> IA_Debug_ToggleAI;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatGym|Input")
	TObjectPtr<UInputAction> IA_Debug_Slomo;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatGym|Input")
	TObjectPtr<UInputAction> IA_Debug_DrawHitbox;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatGym|Input")
	TObjectPtr<UInputAction> IA_Debug_Posture90;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatGym|Input")
	TObjectPtr<UInputAction> IA_Debug_Posture100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatGym|Input")
	TObjectPtr<UInputAction> IA_Debug_GodMode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatGym|Input")
	TObjectPtr<UInputAction> IA_Debug_ResetAll;

	// =========================================================================
	// BlueprintCallable Debug Commands (bindable via IMC or Blueprint nodes)
	// =========================================================================

	/** Finds and caches the nearest AActionBossCharacter to the owning player. */
	UFUNCTION(BlueprintCallable, Category = "CombatGym|Debug")
	AActionBossCharacter* RefreshTargetBoss();

	/** Forces TargetBossRef to immediately execute Pattern 1 (SlowOverhead), 2 (FastDoubleSlash), or 3 (RedThrust). */
	UFUNCTION(BlueprintCallable, Category = "CombatGym|Debug")
	void TriggerBossPattern(int32 PatternIndex);

	UFUNCTION(BlueprintCallable, Category = "CombatGym|Debug")
	void TriggerPattern1() { TriggerBossPattern(1); }

	UFUNCTION(BlueprintCallable, Category = "CombatGym|Debug")
	void TriggerPattern2() { TriggerBossPattern(2); }

	UFUNCTION(BlueprintCallable, Category = "CombatGym|Debug")
	void TriggerPattern3() { TriggerBossPattern(3); }

	/** Key [4]: Toggles repeating LastExecutedPatternIndex every AutoLoopInterval seconds. */
	UFUNCTION(BlueprintCallable, Category = "CombatGym|Debug")
	void ToggleAutoLoopPattern();

	/** Key [F1]: Toggles TargetBossRef AI autonomous chase/attack (Sandbag Mode). */
	UFUNCTION(BlueprintCallable, Category = "CombatGym|Debug")
	void ToggleBossAI();

	/** Key [F2]: Cycles global time dilation (1.0x -> 0.5x -> 0.25x -> 1.0x). */
	UFUNCTION(BlueprintCallable, Category = "CombatGym|Debug")
	void CycleSlowMotion();

	/** Key [F3]: Toggles on-screen GAS monitor & weapon collision DrawDebug shapes. */
	UFUNCTION(BlueprintCallable, Category = "CombatGym|Debug")
	void ToggleDrawDebugShapes();

	/** Sets TargetBossRef posture to Ratio * MaxPosture strictly via GAS GameplayEffect (SetByCaller Data.Debug.SetPosture). */
	UFUNCTION(BlueprintCallable, Category = "CombatGym|Debug")
	void SetBossPostureRatio(float Ratio);

	/** Key [F5]: Sets Boss Posture to 90% via GAS (1 deflect away from Groggy). */
	UFUNCTION(BlueprintCallable, Category = "CombatGym|Debug")
	void SetBossPosture90() { SetBossPostureRatio(0.90f); }

	/** Key [F6]: Sets Boss Posture to 100% via GAS (triggers real Groggy/Execute path). */
	UFUNCTION(BlueprintCallable, Category = "CombatGym|Debug")
	void SetBossPosture100() { SetBossPostureRatio(1.00f); }

	/** Key [F7]: Toggles GAS tag State.Debug.GodMode on the owning player's ASC. */
	UFUNCTION(BlueprintCallable, Category = "CombatGym|Debug")
	void TogglePlayerGodMode();

	/** Key [F8]: Resets Player & Boss transforms, cancels abilities, clears status tags, and applies GE_Debug_FullReset via GAS. */
	UFUNCTION(BlueprintCallable, Category = "CombatGym|Debug")
	void ResetCombatGym();

	/**
	 * Logs exact parry timing offset to screen (2.0s) and spawns a 0.5s green DrawDebug afterimage on success.
	 * Automatically bound to AActionGame_prototypeCharacter::OnParryEvaluated, and also callable from Blueprints.
	 */
	UFUNCTION(BlueprintCallable, Category = "CombatGym|Debug")
	void LogParryTimingResult(bool bSuccess, float OffsetSeconds, FVector WorldLocation);

protected:
	void SetupDebugEnhancedInput();
	void BindPlayerParryDelegate();
	void CacheInitialTransforms();
	void ApplyGasPostureEffect(AActionBossCharacter* Boss, float TargetPostureValue);
	void ApplyGasFullResetEffect(UAbilitySystemComponent* TargetASC, float RestoreHealthValue);
	void DrawOnScreenMonitor();
	void DrawBossWeaponDebugShapes();
	void OnAutoLoopTimerTick();
	void TickAutomatedM2CoopTest(float DeltaTime);
	AActionGame_prototypeCharacter* GetOwningPlayerCharacter() const;

	FTimerHandle AutoLoopTimerHandle;
	int32 CurrentSlomoIndex = 0;
	bool bInputBound = false;
	bool bDelegateBound = false;
	bool bVerifyM2Coop = false;
	int32 M2CoopStage = 0;
	float M2CoopTimer = 0.f;

	FTransform InitialPlayerTransform;
	bool bHasInitialPlayerTransform = false;
	TMap<TWeakObjectPtr<AActionBossCharacter>, FTransform> InitialBossTransforms;
};
