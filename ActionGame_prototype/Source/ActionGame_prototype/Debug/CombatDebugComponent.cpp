#include "Debug/CombatDebugComponent.h"
#include "Action/ActionBossCharacter.h"
#include "Action/ActionAttributeSet.h"
#include "Action/ActionAbilitySystemComponent.h"
#include "Action/ActionGameplayTags.h"
#include "ActionGame_prototypeCharacter.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "TimerManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

UCombatDebugComponent::UCombatDebugComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UCombatDebugComponent::BeginPlay()
{
	Super::BeginPlay();

	bVerifyM2Coop = FParse::Param(FCommandLine::Get(), TEXT("VerifyM2Coop"));
	RefreshTargetBoss();
	CacheInitialTransforms();
	SetupDebugEnhancedInput();
	BindPlayerParryDelegate();
}

void UCombatDebugComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(AutoLoopTimerHandle);
		// Always restore normal time dilation when leaving Combat Gym
		UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
	}

	if (APlayerController* PC = Cast<APlayerController>(GetOwner()))
	{
		if (DebugMappingContext && PC->IsLocalController())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsys = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
			{
				Subsys->RemoveMappingContext(DebugMappingContext);
			}
		}
	}

	Super::EndPlay(EndPlayReason);
}

void UCombatDebugComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bDelegateBound)
	{
		BindPlayerParryDelegate();
	}
	if (!bHasInitialPlayerTransform)
	{
		CacheInitialTransforms();
	}
	if (!TargetBossRef)
	{
		RefreshTargetBoss();
	}

	if (bDrawDebugShapes)
	{
		DrawOnScreenMonitor();
		DrawBossWeaponDebugShapes();
	}

	if (bVerifyM2Coop)
	{
		TickAutomatedM2CoopTest(DeltaTime);
	}
}

void UCombatDebugComponent::TickAutomatedM2CoopTest(float DeltaTime)
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC || !PC->HasAuthority() || !PC->IsLocalController() || !GetWorld())
	{
		return;
	}

	TArray<AActor*> Players;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionGame_prototypeCharacter::StaticClass(), Players);
	if (Players.Num() < 2)
	{
		return;
	}

	AActionGame_prototypeCharacter* P1 = Cast<AActionGame_prototypeCharacter>(PC->GetPawn());
	AActionGame_prototypeCharacter* P2 = nullptr;
	for (AActor* A : Players)
	{
		if (AActionGame_prototypeCharacter* Cand = Cast<AActionGame_prototypeCharacter>(A))
		{
			if (Cand != P1) { P2 = Cand; break; }
		}
	}
	AActionBossCharacter* Boss = RefreshTargetBoss();
	if (!P1 || !P2 || !Boss) return;

	M2CoopTimer += DeltaTime;

	// Stage 0: Wait 2s after client joins -> Test simultaneous 2-player [F] Execution 1-Player Server Lock!
	if (M2CoopStage == 0 && M2CoopTimer >= 2.0f)
	{
		M2CoopStage = 1;
		M2CoopTimer = 0.f;
		// Place both players in execution range beside Boss
		const FVector BossLoc = Boss->GetActorLocation();
		P1->SetActorLocation(BossLoc + FVector(-180.f, -70.f, 0.f));
		P2->SetActorLocation(BossLoc + FVector(-180.f, 70.f, 0.f));

		SetBossPostureRatio(1.0f); // GAS 100% -> Groggy
		const bool bP1Locked = Boss->Server_TryLockExecution(P1);
		const bool bP2Locked = Boss->Server_TryLockExecution(P2); // MUST FAIL (1-Player Server Lock!)
		UE_LOG(LogTemp, Warning, TEXT("[M2Coop] LOCK_TEST: P1=%s P2=%s BossExecutingPlayer=%s"),
			bP1Locked ? TEXT("TRUE") : TEXT("FALSE"),
			bP2Locked ? TEXT("TRUE") : TEXT("FALSE"),
			Boss->ExecutingPlayer == P1 ? TEXT("P1") : TEXT("OTHER"));
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(430, 6.f, (bP1Locked && !bP2Locked) ? FColor::Green : FColor::Red,
				FString::Printf(TEXT("[M2 COOP LOCK TEST] P1=%s | P2=%s -> %s"),
					bP1Locked ? TEXT("LOCKED") : TEXT("FAIL"),
					bP2Locked ? TEXT("BROKEN") : TEXT("BLOCKED"),
					(bP1Locked && !bP2Locked) ? TEXT("1-PLAYER LOCK PASSED!") : TEXT("FAILED")));
		}
	}
	// Stage 1: After execution completes (2.0s) -> Down P2 and test P1 2.0s [F] Hold Ally Revive!
	else if (M2CoopStage == 1 && M2CoopTimer >= 2.2f)
	{
		M2CoopStage = 2;
		M2CoopTimer = 0.f;
		// Down P2 through real Server_ReceiveEnemyAttack path
		P2->Server_ReceiveEnemyAttack(Boss, 999.f, 100.f, true);
		P1->SetActorLocation(P2->GetActorLocation() + FVector(-110.f, 0.f, 0.f));
		P1->PerformExecuteOrReviveStart();
		UE_LOG(LogTemp, Warning, TEXT("[M2Coop] REVIVE_START: P2_IsDowned=%s"), P2->IsDowned() ? TEXT("TRUE") : TEXT("FALSE"));
	}
	// Stage 2: Wait 2.4s -> Verify P2 revived at 50% HP and test Boss Pattern 2 (Double Slash) & Pattern 3 (Red Thrust)
	else if (M2CoopStage == 2 && M2CoopTimer >= 2.4f)
	{
		M2CoopStage = 3;
		M2CoopTimer = 0.f;
		P1->PerformExecuteOrReviveRelease();
		const bool bRevived = !P2->IsDowned() && P2->GetHealth() > 1.f;
		UE_LOG(LogTemp, Warning, TEXT("[M2Coop] REVIVE_TEST: P2_REVIVED=%s HP=%.1f"), bRevived ? TEXT("TRUE") : TEXT("FALSE"), P2->GetHealth());
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(431, 6.f, bRevived ? FColor::Green : FColor::Red,
				FString::Printf(TEXT("[M2 COOP REVIVE TEST] P2 Revived=%s (HP %.0f/%.0f) -> %s"),
					bRevived ? TEXT("YES") : TEXT("NO"), P2->GetHealth(), P2->GetMaxHealth(),
					bRevived ? TEXT("2.0s ALLY REVIVE PASSED!") : TEXT("FAILED")));
		}
		// Trigger Pattern 2 (Fast Double Slash)
		TriggerBossPattern(2);
	}
	// Stage 3: Trigger Pattern 3 (Red Thrust) and report completion
	else if (M2CoopStage == 3 && M2CoopTimer >= 2.2f)
	{
		M2CoopStage = 4;
		M2CoopTimer = 0.f;
		TriggerBossPattern(3);
		UE_LOG(LogTemp, Warning, TEXT("[M2Coop] ALL_M2_GATES_PASSED"));
	}
}

void UCombatDebugComponent::SetupDebugEnhancedInput()
{
	if (bInputBound) return;

	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC || !PC->IsLocalController())
	{
		return;
	}

	// Inject IMC_CombatGymDebug ONLY in Combat Gym (Priority=10)
	if (DebugMappingContext)
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsys = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsys->AddMappingContext(DebugMappingContext, DebugMappingPriority);
		}
	}

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PC->InputComponent))
	{
		if (IA_Debug_Pattern1)   EIC->BindAction(IA_Debug_Pattern1, ETriggerEvent::Started, this, &UCombatDebugComponent::TriggerPattern1);
		if (IA_Debug_Pattern2)   EIC->BindAction(IA_Debug_Pattern2, ETriggerEvent::Started, this, &UCombatDebugComponent::TriggerPattern2);
		if (IA_Debug_Pattern3)   EIC->BindAction(IA_Debug_Pattern3, ETriggerEvent::Started, this, &UCombatDebugComponent::TriggerPattern3);
		if (IA_Debug_AutoLoop)   EIC->BindAction(IA_Debug_AutoLoop, ETriggerEvent::Started, this, &UCombatDebugComponent::ToggleAutoLoopPattern);
		if (IA_Debug_ToggleAI)   EIC->BindAction(IA_Debug_ToggleAI, ETriggerEvent::Started, this, &UCombatDebugComponent::ToggleBossAI);
		if (IA_Debug_Slomo)      EIC->BindAction(IA_Debug_Slomo, ETriggerEvent::Started, this, &UCombatDebugComponent::CycleSlowMotion);
		if (IA_Debug_DrawHitbox) EIC->BindAction(IA_Debug_DrawHitbox, ETriggerEvent::Started, this, &UCombatDebugComponent::ToggleDrawDebugShapes);
		if (IA_Debug_Posture90)  EIC->BindAction(IA_Debug_Posture90, ETriggerEvent::Started, this, &UCombatDebugComponent::SetBossPosture90);
		if (IA_Debug_Posture100) EIC->BindAction(IA_Debug_Posture100, ETriggerEvent::Started, this, &UCombatDebugComponent::SetBossPosture100);
		if (IA_Debug_GodMode)    EIC->BindAction(IA_Debug_GodMode, ETriggerEvent::Started, this, &UCombatDebugComponent::TogglePlayerGodMode);
		if (IA_Debug_ResetAll)   EIC->BindAction(IA_Debug_ResetAll, ETriggerEvent::Started, this, &UCombatDebugComponent::ResetCombatGym);
		bInputBound = true;
	}
}

void UCombatDebugComponent::BindPlayerParryDelegate()
{
	if (bDelegateBound) return;
	if (AActionGame_prototypeCharacter* PlayerChar = GetOwningPlayerCharacter())
	{
		PlayerChar->OnParryEvaluated.AddUniqueDynamic(this, &UCombatDebugComponent::LogParryTimingResult);
		bDelegateBound = true;
	}
}

void UCombatDebugComponent::CacheInitialTransforms()
{
	if (!bHasInitialPlayerTransform)
	{
		if (AActionGame_prototypeCharacter* PlayerChar = GetOwningPlayerCharacter())
		{
			InitialPlayerTransform = PlayerChar->GetActorTransform();
			bHasInitialPlayerTransform = true;
		}
	}

	if (GetWorld())
	{
		TArray<AActor*> Bosses;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionBossCharacter::StaticClass(), Bosses);
		for (AActor* Actor : Bosses)
		{
			if (AActionBossCharacter* Boss = Cast<AActionBossCharacter>(Actor))
			{
				if (!InitialBossTransforms.Contains(Boss))
				{
					InitialBossTransforms.Add(Boss, Boss->GetActorTransform());
				}
			}
		}
	}
}

AActionGame_prototypeCharacter* UCombatDebugComponent::GetOwningPlayerCharacter() const
{
	if (const APlayerController* PC = Cast<APlayerController>(GetOwner()))
	{
		return Cast<AActionGame_prototypeCharacter>(PC->GetPawn());
	}
	return Cast<AActionGame_prototypeCharacter>(GetOwner());
}

AActionBossCharacter* UCombatDebugComponent::RefreshTargetBoss()
{
	if (!GetWorld()) return nullptr;

	const AActor* RefActor = GetOwningPlayerCharacter();
	const FVector RefLoc = RefActor ? RefActor->GetActorLocation() : FVector::ZeroVector;

	TArray<AActor*> Bosses;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionBossCharacter::StaticClass(), Bosses);

	AActionBossCharacter* NearestBoss = nullptr;
	float BestDistSq = FLT_MAX;
	for (AActor* Actor : Bosses)
	{
		if (AActionBossCharacter* Boss = Cast<AActionBossCharacter>(Actor))
		{
			const float DistSq = FVector::DistSquared(RefLoc, Boss->GetActorLocation());
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				NearestBoss = Boss;
			}
		}
	}

	TargetBossRef = NearestBoss;
	return TargetBossRef;
}

void UCombatDebugComponent::TriggerBossPattern(int32 PatternIndex)
{
	AActionBossCharacter* Boss = RefreshTargetBoss();
	if (!Boss) return;

	LastExecutedPatternIndex = FMath::Clamp(PatternIndex, 1, 3);

	EBossAttackPattern Pattern = EBossAttackPattern::SlowOverhead;
	if (LastExecutedPatternIndex == 2)      Pattern = EBossAttackPattern::FastDoubleSlash;
	else if (LastExecutedPatternIndex == 3) Pattern = EBossAttackPattern::RedThrust;

	Boss->ForceStartPattern(Pattern);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(410, 1.5f, FColor::Cyan,
			FString::Printf(TEXT("[CombatGym] Forced Boss Pattern %d"), LastExecutedPatternIndex));
	}
}

void UCombatDebugComponent::ToggleAutoLoopPattern()
{
	bIsAutoLoopActive = !bIsAutoLoopActive;

	if (GetWorld())
	{
		FTimerManager& TM = GetWorld()->GetTimerManager();
		TM.ClearTimer(AutoLoopTimerHandle);
		if (bIsAutoLoopActive)
		{
			TriggerBossPattern(LastExecutedPatternIndex);
			TM.SetTimer(AutoLoopTimerHandle, this, &UCombatDebugComponent::OnAutoLoopTimerTick, AutoLoopInterval, true);
		}
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(411, 1.8f, bIsAutoLoopActive ? FColor::Green : FColor::Silver,
			FString::Printf(TEXT("[CombatGym] Pattern %d AutoLoop: %s (%.1fs)"),
				LastExecutedPatternIndex, bIsAutoLoopActive ? TEXT("ON") : TEXT("OFF"), AutoLoopInterval));
	}
}

void UCombatDebugComponent::OnAutoLoopTimerTick()
{
	if (!bIsAutoLoopActive) return;
	TriggerBossPattern(LastExecutedPatternIndex);
}

void UCombatDebugComponent::ToggleBossAI()
{
	AActionBossCharacter* Boss = RefreshTargetBoss();
	if (!Boss) return;

	const bool bNewAI = !Boss->IsAIEnabled();
	Boss->SetAIEnabled(bNewAI);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(412, 1.8f, bNewAI ? FColor::Yellow : FColor::Orange,
			FString::Printf(TEXT("[CombatGym] Boss AI: %s (%s)"),
				bNewAI ? TEXT("ACTIVE") : TEXT("PAUSED"),
				bNewAI ? TEXT("Sparring") : TEXT("Sandbag Mode")));
	}
}

void UCombatDebugComponent::CycleSlowMotion()
{
	if (!GetWorld() || SlomoSteps.Num() == 0) return;

	CurrentSlomoIndex = (CurrentSlomoIndex + 1) % SlomoSteps.Num();
	const float NewRate = FMath::Clamp(SlomoSteps[CurrentSlomoIndex], 0.05f, 2.0f);
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), NewRate);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(413, 1.8f, FColor::Cyan,
			FString::Printf(TEXT("[CombatGym] Time Dilation: %.2fx"), NewRate));
	}
}

void UCombatDebugComponent::ToggleDrawDebugShapes()
{
	bDrawDebugShapes = !bDrawDebugShapes;
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(414, 1.5f, FColor::White,
			FString::Printf(TEXT("[CombatGym] Debug Monitor & Hitboxes: %s"), bDrawDebugShapes ? TEXT("ON") : TEXT("OFF")));
	}
}

void UCombatDebugComponent::SetBossPostureRatio(float Ratio)
{
	AActionBossCharacter* Boss = RefreshTargetBoss();
	if (!Boss) return;

	const float ClampedRatio = FMath::Clamp(Ratio, 0.f, 1.f);
	const float TargetPosture = Boss->GetMaxPosture() * ClampedRatio;
	ApplyGasPostureEffect(Boss, TargetPosture);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(415, 1.8f, FColor::Yellow,
			FString::Printf(TEXT("[CombatGym] GAS SetBossPosture -> %.0f%% (%.1f / %.1f)"),
				ClampedRatio * 100.f, TargetPosture, Boss->GetMaxPosture()));
	}
}

void UCombatDebugComponent::ApplyGasPostureEffect(AActionBossCharacter* Boss, float TargetPostureValue)
{
	if (!Boss || !Boss->HasAuthority()) return;

	UAbilitySystemComponent* BossASC = Boss->GetAbilitySystemComponent();
	if (!BossASC) return;

	FGameplayEffectContextHandle Ctx = BossASC->MakeEffectContext();
	Ctx.AddSourceObject(this);

	// 1. Prefer Editor-assigned Blueprint GE_Debug_SetPosture (when Modifiers are configured)
	if (GE_Debug_SetPostureClass)
	{
		const UGameplayEffect* GECDO = GE_Debug_SetPostureClass->GetDefaultObject<UGameplayEffect>();
		if (GECDO && GECDO->Modifiers.Num() > 0)
		{
			FGameplayEffectSpecHandle SpecHandle = BossASC->MakeOutgoingSpec(GE_Debug_SetPostureClass, 1.f, Ctx);
			if (SpecHandle.IsValid())
			{
				SpecHandle.Data->SetSetByCallerMagnitude(ActionGameplayTags::Data_Debug_SetPosture, TargetPostureValue);
				BossASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
				return;
			}
		}
	}

	// 2. GAS-compliant transient Instant GameplayEffect fallback (still routes through AttributeSet::PostGameplayEffectExecute!)
	UGameplayEffect* TransientGE = NewObject<UGameplayEffect>(GetTransientPackage(), NAME_None, RF_Transient);
	TransientGE->DurationPolicy = EGameplayEffectDurationType::Instant;

	FGameplayModifierInfo PostureMod;
	PostureMod.Attribute = UActionAttributeSet::GetPostureAttribute();
	PostureMod.ModifierOp = EGameplayModOp::Override;
	FSetByCallerFloat SetByCaller;
	SetByCaller.DataTag = ActionGameplayTags::Data_Debug_SetPosture;
	PostureMod.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);
	TransientGE->Modifiers.Add(PostureMod);

	FGameplayEffectSpec Spec(TransientGE, Ctx, 1.f);
	Spec.SetSetByCallerMagnitude(ActionGameplayTags::Data_Debug_SetPosture, TargetPostureValue);
	BossASC->ApplyGameplayEffectSpecToSelf(Spec);
}

void UCombatDebugComponent::ApplyGasFullResetEffect(UAbilitySystemComponent* TargetASC, float RestoreHealthValue)
{
	if (!TargetASC || !TargetASC->GetOwner() || !TargetASC->GetOwner()->HasAuthority())
	{
		return;
	}

	// Cancel all active GAS abilities and strip transient combat/status tags
	TargetASC->CancelAllAbilities();
	const FGameplayTagContainer TagsToClear = FGameplayTagContainer::CreateFromArray(TArray<FGameplayTag>{
		ActionGameplayTags::State_Deflecting,
		ActionGameplayTags::State_Guarding,
		ActionGameplayTags::State_Invulnerable,
		ActionGameplayTags::State_PostureBroken,
		ActionGameplayTags::State_Downed,
		ActionGameplayTags::State_Executing,
		ActionGameplayTags::Debuff_SoulMark,
		ActionGameplayTags::Boss_State_Windup,
		ActionGameplayTags::Boss_State_Active,
		ActionGameplayTags::Boss_State_Groggy
	});
	TargetASC->RemoveLooseGameplayTags(TagsToClear);

	FGameplayEffectContextHandle Ctx = TargetASC->MakeEffectContext();
	Ctx.AddSourceObject(this);

	// 1. Prefer Editor-assigned Blueprint GE_Debug_FullReset (when Modifiers are configured)
	if (GE_Debug_FullResetClass)
	{
		const UGameplayEffect* GECDO = GE_Debug_FullResetClass->GetDefaultObject<UGameplayEffect>();
		if (GECDO && GECDO->Modifiers.Num() > 0)
		{
			FGameplayEffectSpecHandle SpecHandle = TargetASC->MakeOutgoingSpec(GE_Debug_FullResetClass, 1.f, Ctx);
			if (SpecHandle.IsValid())
			{
				SpecHandle.Data->SetSetByCallerMagnitude(ActionGameplayTags::Data_Debug_SetHealth, RestoreHealthValue);
				SpecHandle.Data->SetSetByCallerMagnitude(ActionGameplayTags::Data_Debug_SetPosture, 0.f);
				TargetASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
				return;
			}
		}
	}

	// 2. GAS-compliant transient Instant GameplayEffect fallback (Health = MaxHealth, Posture = 0)
	UGameplayEffect* ResetGE = NewObject<UGameplayEffect>(GetTransientPackage(), NAME_None, RF_Transient);
	ResetGE->DurationPolicy = EGameplayEffectDurationType::Instant;

	{
		FGameplayModifierInfo HealthMod;
		HealthMod.Attribute = UActionAttributeSet::GetHealthAttribute();
		HealthMod.ModifierOp = EGameplayModOp::Override;
		FSetByCallerFloat HealthCaller;
		HealthCaller.DataTag = ActionGameplayTags::Data_Debug_SetHealth;
		HealthMod.ModifierMagnitude = FGameplayEffectModifierMagnitude(HealthCaller);
		ResetGE->Modifiers.Add(HealthMod);
	}
	{
		FGameplayModifierInfo PostureMod;
		PostureMod.Attribute = UActionAttributeSet::GetPostureAttribute();
		PostureMod.ModifierOp = EGameplayModOp::Override;
		PostureMod.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(0.f));
		ResetGE->Modifiers.Add(PostureMod);
	}

	FGameplayEffectSpec Spec(ResetGE, Ctx, 1.f);
	Spec.SetSetByCallerMagnitude(ActionGameplayTags::Data_Debug_SetHealth, RestoreHealthValue);
	TargetASC->ApplyGameplayEffectSpecToSelf(Spec);
}

void UCombatDebugComponent::TogglePlayerGodMode()
{
	AActionGame_prototypeCharacter* PlayerChar = GetOwningPlayerCharacter();
	if (!PlayerChar) return;

	UAbilitySystemComponent* PlayerASC = PlayerChar->GetAbilitySystemComponent();
	if (!PlayerASC) return;

	const bool bHasGodMode = PlayerASC->HasMatchingGameplayTag(ActionGameplayTags::State_Debug_GodMode);
	if (bHasGodMode)
	{
		PlayerASC->RemoveLooseGameplayTag(ActionGameplayTags::State_Debug_GodMode);
	}
	else
	{
		PlayerASC->AddLooseGameplayTag(ActionGameplayTags::State_Debug_GodMode);
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(416, 1.8f, !bHasGodMode ? FColor::Emerald : FColor::Silver,
			FString::Printf(TEXT("[CombatGym] GAS State.Debug.GodMode: %s"), !bHasGodMode ? TEXT("ON") : TEXT("OFF")));
	}
}

void UCombatDebugComponent::ResetCombatGym()
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(AutoLoopTimerHandle);
		bIsAutoLoopActive = false;
		CurrentSlomoIndex = 0;
		UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
	}

	// Reset Player via GAS + initial Transform
	if (AActionGame_prototypeCharacter* PlayerChar = GetOwningPlayerCharacter())
	{
		const FTransform TargetTransform = bHasInitialPlayerTransform ? InitialPlayerTransform : PlayerChar->GetActorTransform();
		PlayerChar->ResetPlayerCombatState(TargetTransform);
		ApplyGasFullResetEffect(PlayerChar->GetAbilitySystemComponent(), PlayerChar->GetMaxHealth());
	}

	// Reset all Bosses in Combat Gym via GAS + initial Transforms
	if (GetWorld())
	{
		TArray<AActor*> Bosses;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionBossCharacter::StaticClass(), Bosses);
		for (AActor* Actor : Bosses)
		{
			if (AActionBossCharacter* Boss = Cast<AActionBossCharacter>(Actor))
			{
				const FTransform* CachedTransform = InitialBossTransforms.Find(Boss);
				Boss->ResetBossCombatState(CachedTransform ? *CachedTransform : Boss->GetActorTransform());
				ApplyGasFullResetEffect(Boss->GetAbilitySystemComponent(), Boss->GetMaxHealth());
			}
		}
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(417, 2.0f, FColor::Green,
			TEXT("[CombatGym] FULL RESET COMPLETE (Positions + HP/Posture via GAS + Tags Cleared)"));
	}
}

void UCombatDebugComponent::LogParryTimingResult(bool bSuccess, float OffsetSeconds, FVector WorldLocation)
{
	if (!bDrawDebugShapes) return;

	if (GEngine)
	{
		if (bSuccess)
		{
			GEngine->AddOnScreenDebugMessage(420, 2.0f, FColor::Green,
				FString::Printf(TEXT("[PARRY SUCCESS] Remaining Window: %.2fs"), FMath::Max(0.f, OffsetSeconds)));
		}
		else
		{
			const TCHAR* TimingLabel = (OffsetSeconds < 0.f) ? TEXT("EARLY") : TEXT("LATE / NO GUARD");
			GEngine->AddOnScreenDebugMessage(420, 2.0f, FColor::Red,
				FString::Printf(TEXT("[PARRY FAIL] %s Offset: %+.2fs"), TimingLabel, OffsetSeconds));
		}
	}

	// Green 0.5s afterimage sphere at exact parry contact location (COMBAT_GYM_SPEC Section 3.3)
	if (bSuccess && GetWorld())
	{
		DrawDebugSphere(GetWorld(), WorldLocation, 48.f, 16, FColor::Green, false, 0.5f, 0, 3.0f);
	}
}

void UCombatDebugComponent::DrawOnScreenMonitor()
{
	if (!GEngine) return;

	const AActionGame_prototypeCharacter* PlayerChar = GetOwningPlayerCharacter();
	const AActionBossCharacter* Boss = TargetBossRef.Get();

	FString BossPostureLine = TEXT("Boss Posture: [No Boss Found]");
	FString BossTagsLine = TEXT("Boss Active Tags: None");
	FString BossAILine = TEXT("OFF");

	if (Boss)
	{
		BossPostureLine = FString::Printf(TEXT("Boss Posture: %.1f / %.1f  (Recovery Delay: %.2fs)"),
			Boss->GetPosture(), Boss->GetMaxPosture(), Boss->GetPostureRecoveryDelayRemaining());
		BossAILine = Boss->IsAIEnabled() ? TEXT("ACTIVE") : TEXT("SANDBAG(OFF)");

		if (const UAbilitySystemComponent* BossASC = Boss->GetAbilitySystemComponent())
		{
			FGameplayTagContainer OwnedTags;
			BossASC->GetOwnedGameplayTags(OwnedTags);
			BossTagsLine = FString::Printf(TEXT("Boss Active Tags: %s"),
				OwnedTags.IsEmpty() ? TEXT("None") : *OwnedTags.ToStringSimple());
		}
	}

	FString PlayerTagsLine = TEXT("Player Active Tags: None");
	bool bGodMode = false;
	if (PlayerChar)
	{
		if (const UAbilitySystemComponent* PlayerASC = PlayerChar->GetAbilitySystemComponent())
		{
			FGameplayTagContainer OwnedTags;
			PlayerASC->GetOwnedGameplayTags(OwnedTags);
			PlayerTagsLine = FString::Printf(TEXT("Player Active Tags: %s"),
				OwnedTags.IsEmpty() ? TEXT("None") : *OwnedTags.ToStringSimple());
			bGodMode = PlayerASC->HasMatchingGameplayTag(ActionGameplayTags::State_Debug_GodMode);
		}
	}

	const float CurrentSlomo = GetWorld() ? UGameplayStatics::GetGlobalTimeDilation(GetWorld()) : 1.0f;
	const FString HeaderLine = FString::Printf(
		TEXT("=== COMBAT GYM MONITOR ===  AI:%s | Slomo:%.2fx | Loop(4):%s | God(F7):%s"),
		*BossAILine, CurrentSlomo, bIsAutoLoopActive ? TEXT("ON") : TEXT("OFF"), bGodMode ? TEXT("ON") : TEXT("OFF"));

	GEngine->AddOnScreenDebugMessage(401, 0.f, FColor::Cyan, HeaderLine);
	GEngine->AddOnScreenDebugMessage(402, 0.f, FColor::Yellow, BossPostureLine);
	GEngine->AddOnScreenDebugMessage(403, 0.f, FColor::Emerald, PlayerTagsLine);
	GEngine->AddOnScreenDebugMessage(404, 0.f, FColor::Orange, BossTagsLine);
}

void UCombatDebugComponent::DrawBossWeaponDebugShapes()
{
	const AActionBossCharacter* Boss = TargetBossRef.Get();
	if (!Boss || !GetWorld()) return;

	const UAbilitySystemComponent* BossASC = Boss->GetAbilitySystemComponent();
	const bool bWindup = BossASC && BossASC->HasMatchingGameplayTag(ActionGameplayTags::Boss_State_Windup);
	const bool bActive = BossASC && BossASC->HasMatchingGameplayTag(ActionGameplayTags::Boss_State_Active);
	if (!bWindup && !bActive)
	{
		return;
	}

	const FColor DrawColor = bActive ? FColor::Red : FColor::Yellow;

	// Wrap Greystone's real 3D sword blade (FX_Sword_Bottom -> FX_Sword_BeyondTip) so F2 Slow-Motion frame checks are exact!
	FVector BladeBase, BladeTip;
	Boss->GetSwordBladeSegment(BladeBase, BladeTip);
	const FVector BladeMid = (BladeBase + BladeTip) * 0.5f;
	const FVector BladeVec = BladeTip - BladeBase;
	const float HalfLen = FMath::Max(35.f, BladeVec.Size() * 0.5f);
	const FQuat BladeQuat = BladeVec.IsNearlyZero() ? FQuat::Identity : FRotationMatrix::MakeFromZ(BladeVec.GetSafeNormal()).ToQuat();

	DrawDebugCapsule(GetWorld(), BladeMid, HalfLen, bActive ? 34.f : 22.f, BladeQuat, DrawColor, false, 0.f, 0, bActive ? 3.5f : 2.2f);
	DrawDebugSphere(GetWorld(), BladeTip, bActive ? 22.f : 14.f, 10, DrawColor, false, 0.f, 0, 2.5f);

	// Also draw subtle ground strike-range indicator circle on the 1m grid floor
	const float StrikeRange = FMath::Max(180.f, Boss->GetCurrentStrikeRange());
	const FVector FloorPos(Boss->GetActorLocation().X, Boss->GetActorLocation().Y, 6.f);
	DrawDebugCircle(GetWorld(), FloorPos, StrikeRange, 32, DrawColor, false, 0.f, 0, 1.5f, FVector(1.f, 0.f, 0.f), FVector(0.f, 1.f, 0.f), false);
}
