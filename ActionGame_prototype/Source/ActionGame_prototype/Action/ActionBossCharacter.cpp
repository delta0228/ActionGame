#include "Action/ActionBossCharacter.h"
#include "Action/ActionAbilitySystemComponent.h"
#include "Action/ActionAttributeSet.h"
#include "Action/ActionGameplayTags.h"
#include "Action/ActionVFXActor.h"
#include "ActionGame_prototypeCharacter.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AActionBossCharacter::AActionBossCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);

	// Towering Greatsword Knight boss silhouette
	GetCapsuleComponent()->InitCapsuleSize(55.f, 120.f);
	SetActorScale3D(FVector(1.22f, 1.22f, 1.22f));

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->MaxWalkSpeed = 290.f;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 360.f, 0.f);

	// Hide default mannequin so sculpted Black-Armored Knight 3D model takes center stage
	GetMesh()->SetVisibility(false, true);

	// Real sculpted CC0 Black-Armored Knight 3D Model (extent Z=95.4 -> center at Z=-24 rests cleanly on floor at -120)
	KnightBodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("KnightBodyMesh"));
	KnightBodyMesh->SetupAttachment(RootComponent);
	KnightBodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> KnightFinder(TEXT("/Game/HighResArt/CC0/Boss_BlackKnight/Boss_BlackKnight/StaticMeshes/Boss_BlackKnight.Boss_BlackKnight"));
	if (KnightFinder.Succeeded())
	{
		KnightBodyMesh->SetStaticMesh(KnightFinder.Object);
	}
	KnightBodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -20.f));
	KnightBodyMesh->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	KnightBodyMesh->SetRelativeScale3D(FVector(1.08f, 1.08f, 1.08f));

	// Dynamic Telegraph Light (subtle crimson / gold rim highlight)
	TelegraphLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("TelegraphLight"));
	TelegraphLight->SetupAttachment(RootComponent);
	TelegraphLight->SetRelativeLocation(FVector(35.f, 0.f, 75.f));
	TelegraphLight->SetIntensity(0.f);
	TelegraphLight->SetAttenuationRadius(360.f);

	// Real sculpted CC0 Claymore Greatsword attached to right hand/side pivot
	SwordPivot = CreateDefaultSubobject<USceneComponent>(TEXT("SwordPivot"));
	SwordPivot->SetupAttachment(RootComponent);
	SwordPivot->SetRelativeLocation(FVector(20.f, 44.f, 8.f));

	ClaymoreMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ClaymoreMesh"));
	ClaymoreMesh->SetupAttachment(SwordPivot);
	ClaymoreMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ClaymoreFinder(TEXT("/Game/HighResArt/CC0/Boss_Claymore/Boss_Claymore/StaticMeshes/Boss_Claymore.Boss_Claymore"));
	if (ClaymoreFinder.Succeeded())
	{
		ClaymoreMesh->SetStaticMesh(ClaymoreFinder.Object);
	}
	// Claymore mesh is vertical (+Z, extent 95); tilt forward along +X
	ClaymoreMesh->SetRelativeLocation(FVector(92.f, 0.f, 0.f));
	ClaymoreMesh->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
	ClaymoreMesh->SetRelativeScale3D(FVector(1.15f, 1.15f, 1.15f));

	// GAS components (Minimal replication for AI boss)
	AbilitySystemComponent = CreateDefaultSubobject<UActionAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);

	AttributeSet = CreateDefaultSubobject<UActionAttributeSet>(TEXT("AttributeSet"));
}

UAbilitySystemComponent* AActionBossCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AActionBossCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AActionBossCharacter, CurrentPattern);
	DOREPLIFETIME(AActionBossCharacter, CurrentPhase);
	DOREPLIFETIME(AActionBossCharacter, ExecutingPlayer);
}

void AActionBossCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
	}

	if (HasAuthority() && AttributeSet)
	{
		AttributeSet->InitMaxHealth(600.f);
		AttributeSet->InitHealth(600.f);
		AttributeSet->InitMaxPosture(100.f);
		AttributeSet->InitPosture(0.f);
		AttributeSet->InitMaxSoul(0.f);
		AttributeSet->InitSoul(0.f);
	}
}

void AActionBossCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateSwordVisualPose(DeltaTime);

	if (!HasAuthority() || IsDead())
	{
		return;
	}

	// Posture slow recovery after 3.5s out of combat (paused during player Resonance R)
	const float Now = GetWorld()->GetTimeSeconds();
	if (CurrentPhase != EBossActionPhase::PostureBroken &&
		CurrentPhase != EBossActionPhase::BeingExecuted &&
		Now > LastHitOrDeflectTime + 3.5f &&
		Now > PostureRecoveryPausedUntil &&
		AttributeSet && AttributeSet->GetPosture() > 0.f)
	{
		AttributeSet->SetPosture(FMath::Max(0.f, AttributeSet->GetPosture() - 8.f * DeltaTime));
	}

	UpdateBossAI(DeltaTime);
}

float AActionBossCharacter::GetHealth() const
{
	return AttributeSet ? AttributeSet->GetHealth() : 0.f;
}

float AActionBossCharacter::GetMaxHealth() const
{
	return AttributeSet ? AttributeSet->GetMaxHealth() : 600.f;
}

float AActionBossCharacter::GetPosture() const
{
	return AttributeSet ? AttributeSet->GetPosture() : 0.f;
}

float AActionBossCharacter::GetMaxPosture() const
{
	return AttributeSet ? AttributeSet->GetMaxPosture() : 100.f;
}

void AActionBossCharacter::UpdateSwordVisualPose(float DeltaTime)
{
	if (!SwordPivot)
	{
		return;
	}

	if (CurrentPhase == EBossActionPhase::WindUp)
	{
		if (CurrentPattern == EBossAttackPattern::SlowOverhead)
		{
			TargetSwordPivotRot = FRotator(80.f, -20.f, 0.f); // Raised high overhead
		}
		else if (CurrentPattern == EBossAttackPattern::FastDoubleSlash)
		{
			TargetSwordPivotRot = FRotator(10.f, 95.f, 0.f); // Pulled wide right
		}
		else if (CurrentPattern == EBossAttackPattern::RedThrust)
		{
			TargetSwordPivotRot = FRotator(0.f, 0.f, 0.f); // Cocked straight forward
		}
	}
	else if (CurrentPhase == EBossActionPhase::Active)
	{
		if (CurrentPattern == EBossAttackPattern::SlowOverhead)
		{
			TargetSwordPivotRot = FRotator(-35.f, 0.f, 0.f); // Slammed down
		}
		else if (CurrentPattern == EBossAttackPattern::FastDoubleSlash)
		{
			TargetSwordPivotRot = FRotator(0.f, -110.f, 0.f); // Swept across
		}
		else if (CurrentPattern == EBossAttackPattern::RedThrust)
		{
			TargetSwordPivotRot = FRotator(0.f, 0.f, 0.f);
		}
	}
	else if (CurrentPhase == EBossActionPhase::PostureBroken || CurrentPhase == EBossActionPhase::BeingExecuted)
	{
		TargetSwordPivotRot = FRotator(-55.f, 30.f, 0.f); // Dropped guard / staggered
	}
	else
	{
		TargetSwordPivotRot = FRotator(20.f, 35.f, 0.f); // Combat ready stance
	}

	const float InterpSpeed = (CurrentPhase == EBossActionPhase::Active) ? 28.f : 8.f;
	const FRotator NewRot = FMath::RInterpTo(SwordPivot->GetRelativeRotation(), TargetSwordPivotRot, DeltaTime, InterpSpeed);
	SwordPivot->SetRelativeRotation(NewRot);

	// Subtle procedural body combat lean/stagger/stride bob on sculpted Black-Armored Knight
	if (KnightBodyMesh)
	{
		const float SpeedRatio = FMath::Clamp(GetVelocity().Size2D() / 280.f, 0.f, 1.f);
		const float WalkBob = FMath::Sin(GetWorld()->GetTimeSeconds() * 9.f) * 5.f * SpeedRatio;
		float TargetLean = 0.f;
		if (CurrentPhase == EBossActionPhase::WindUp) TargetLean = -12.f;
		else if (CurrentPhase == EBossActionPhase::Active) TargetLean = 18.f;
		else if (CurrentPhase == EBossActionPhase::PostureBroken) TargetLean = 26.f;

		const FRotator CurR = KnightBodyMesh->GetRelativeRotation();
		KnightBodyMesh->SetRelativeRotation(FMath::RInterpTo(CurR, FRotator(0.f, -90.f, TargetLean), DeltaTime, 10.f));
		KnightBodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -20.f + WalkBob));
	}

	// Tasteful rim highlight light (no blinding white blowout!)
	if (TelegraphLight)
	{
		if (CurrentPhase == EBossActionPhase::PostureBroken)
		{
			TelegraphLight->SetLightColor(FLinearColor(1.f, 0.78f, 0.12f));
			TelegraphLight->SetIntensity(14000.f);
		}
		else if (CurrentPhase == EBossActionPhase::WindUp || CurrentPhase == EBossActionPhase::Active)
		{
			if (CurrentPattern == EBossAttackPattern::RedThrust)
			{
				TelegraphLight->SetLightColor(FLinearColor(1.f, 0.06f, 0.06f));
				TelegraphLight->SetIntensity(22000.f);
			}
			else
			{
				TelegraphLight->SetLightColor(FLinearColor(1.f, 0.85f, 0.45f));
				TelegraphLight->SetIntensity(9000.f);
			}
		}
		else
		{
			TelegraphLight->SetIntensity(FMath::FInterpTo(TelegraphLight->Intensity, 0.f, DeltaTime, 10.f));
		}
	}
}

AActionGame_prototypeCharacter* AActionBossCharacter::FindNearestLivingPlayer() const
{
	AActionGame_prototypeCharacter* BestPlayer = nullptr;
	float BestDistSq = FLT_MAX;

	TArray<AActor*> Players;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionGame_prototypeCharacter::StaticClass(), Players);
	for (AActor* Actor : Players)
	{
		AActionGame_prototypeCharacter* Player = Cast<AActionGame_prototypeCharacter>(Actor);
		if (Player && !Player->IsDowned())
		{
			const float DistSq = FVector::DistSquared(GetActorLocation(), Player->GetActorLocation());
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				BestPlayer = Player;
			}
		}
	}
	return BestPlayer;
}

void AActionBossCharacter::UpdateBossAI(float DeltaTime)
{
	if (CurrentPhase != EBossActionPhase::Idle)
	{
		return;
	}

	AActionGame_prototypeCharacter* Target = FindNearestLivingPlayer();
	if (!Target)
	{
		return;
	}

	FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	ToTarget.Z = 0.f;
	const float Dist = ToTarget.Size();

	if (Dist > 10.f)
	{
		const FRotator LookRot = ToTarget.Rotation();
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.f, LookRot.Yaw, 0.f), DeltaTime, 6.f));
	}

	NextAttackCooldown -= DeltaTime;

	// Approach player if outside greatsword reach
	if (Dist > 260.f && Dist < 2400.f)
	{
		AddMovementInput(ToTarget.GetSafeNormal(), 1.0f);
	}

	if (Dist <= 340.f && NextAttackCooldown <= 0.f)
	{
		// Cycle cleanly through all 3 spec patterns: Overhead -> Double Slash -> Red Thrust
		EBossAttackPattern NextPattern = EBossAttackPattern::SlowOverhead;
		const int32 Mod = PatternCycleIndex % 3;
		if (Mod == 1)
		{
			NextPattern = EBossAttackPattern::FastDoubleSlash;
		}
		else if (Mod == 2)
		{
			NextPattern = EBossAttackPattern::RedThrust;
		}
		PatternCycleIndex++;
		StartPattern(NextPattern);
	}
}

void AActionBossCharacter::StartPattern(EBossAttackPattern Pattern)
{
	if (!HasAuthority() || IsDead())
	{
		return;
	}

	CurrentPattern = Pattern;
	CurrentPhase = EBossActionPhase::WindUp;

	AActionGame_prototypeCharacter* Target = FindNearestLivingPlayer();
	FVector Dir = GetActorForwardVector();
	if (Target)
	{
		Dir = (Target->GetActorLocation() - GetActorLocation());
		Dir.Z = 0.f;
		if (!Dir.IsNearlyZero())
		{
			Dir.Normalize();
			SetActorRotation(FRotator(0.f, Dir.Rotation().Yaw, 0.f));
		}
	}

	Multicast_PlayTelegraphFX(Pattern, Dir);

	// Exaggerated wind-up (0.6~0.8s) per ANIMATION_GUIDE.md
	float WindUpTime = 0.75f;
	if (Pattern == EBossAttackPattern::FastDoubleSlash)
	{
		WindUpTime = 0.50f;
	}
	else if (Pattern == EBossAttackPattern::RedThrust)
	{
		WindUpTime = 0.78f;
	}

	GetWorldTimerManager().SetTimer(PhaseTimerHandle, [this]()
	{
		ExecutePatternStrike(false);
	}, WindUpTime, false);
}

void AActionBossCharacter::ExecutePatternStrike(bool bIsSecondHit)
{
	if (!HasAuthority() || CurrentPhase == EBossActionPhase::PostureBroken || CurrentPhase == EBossActionPhase::BeingExecuted || IsDead())
	{
		return;
	}

	CurrentPhase = EBossActionPhase::Active;

	const FVector Origin = GetActorLocation();
	const FVector Forward = GetActorForwardVector();
	const bool bIsRedThrust = (CurrentPattern == EBossAttackPattern::RedThrust);

	// Forward lunge on Red Thrust
	if (bIsRedThrust)
	{
		LaunchCharacter(Forward * 950.f + FVector(0.f, 0.f, 80.f), true, false);
	}

	Multicast_PlayStrikeFX(CurrentPattern, Origin, Forward);

	// Evaluate hits against all living players in strike arc
	const float StrikeRange = bIsRedThrust ? 430.f : 310.f;
	const float MinDot = bIsRedThrust ? 0.65f : 0.15f;
	float HealthDmg = 28.f;
	float PostureDmg = 24.f;
	float DeflectPostureOnBoss = 28.f;

	if (CurrentPattern == EBossAttackPattern::FastDoubleSlash)
	{
		HealthDmg = bIsSecondHit ? 22.f : 18.f;
		PostureDmg = 18.f;
		DeflectPostureOnBoss = 22.f;
	}
	else if (bIsRedThrust)
	{
		HealthDmg = 40.f;
		PostureDmg = 35.f;
		DeflectPostureOnBoss = 0.f;
	}

	TArray<AActor*> Players;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionGame_prototypeCharacter::StaticClass(), Players);
	for (AActor* Actor : Players)
	{
		AActionGame_prototypeCharacter* Player = Cast<AActionGame_prototypeCharacter>(Actor);
		if (!Player || Player->IsDowned())
		{
			continue;
		}

		FVector ToPlayer = Player->GetActorLocation() - Origin;
		ToPlayer.Z = 0.f;
		const float Dist = ToPlayer.Size();
		if (Dist <= StrikeRange && (Dist < 50.f || FVector::DotProduct(Forward, ToPlayer.GetSafeNormal()) >= MinDot))
		{
			const bool bWasDeflected = Player->Server_ReceiveEnemyAttack(this, HealthDmg, PostureDmg, bIsRedThrust);
			if (bWasDeflected)
			{
				// Perfect Deflect deals heavy Posture damage to Boss + local hitstop
				Server_ApplyCombatHit(Player, 0.f, DeflectPostureOnBoss, true);
			}
		}
	}

	// Schedule 2nd hit for Fast Double Slash ("탕-탕!" rhythm)
	if (CurrentPattern == EBossAttackPattern::FastDoubleSlash && !bIsSecondHit)
	{
		GetWorldTimerManager().SetTimer(SecondHitTimerHandle, [this]()
		{
			ExecutePatternStrike(true);
		}, 0.38f, false);
		return;
	}

	// Transition to short Recovery then Idle
	GetWorldTimerManager().SetTimer(PhaseTimerHandle, [this]()
	{
		if (CurrentPhase == EBossActionPhase::Active)
		{
			CurrentPhase = EBossActionPhase::Recovery;
			GetWorldTimerManager().SetTimer(PhaseTimerHandle, [this]()
			{
				if (CurrentPhase == EBossActionPhase::Recovery)
				{
					CurrentPhase = EBossActionPhase::Idle;
					CurrentPattern = EBossAttackPattern::None;
					NextAttackCooldown = 1.35f;
				}
			}, 0.65f, false);
		}
	}, 0.14f, false);
}

void AActionBossCharacter::Server_ApplyCombatHit(AActor* Attacker, float HealthDamage, float PostureDamage, bool bIsDeflectCounter)
{
	if (!HasAuthority() || IsDead() || !AttributeSet)
	{
		return;
	}

	LastHitOrDeflectTime = GetWorld()->GetTimeSeconds();

	const float NewHealth = FMath::Clamp(AttributeSet->GetHealth() - HealthDamage, 0.f, AttributeSet->GetMaxHealth());
	AttributeSet->SetHealth(NewHealth);

	if (CurrentPhase != EBossActionPhase::PostureBroken && CurrentPhase != EBossActionPhase::BeingExecuted)
	{
		const float NewPosture = FMath::Clamp(AttributeSet->GetPosture() + PostureDamage, 0.f, AttributeSet->GetMaxPosture());
		AttributeSet->SetPosture(NewPosture);

		if (NewPosture >= AttributeSet->GetMaxPosture())
		{
			EnterPostureBroken();
		}
	}

	// Local Hitstop (never GlobalTimeDilation)
	const float HitstopDur = bIsDeflectCounter ? 0.06f : 0.03f;
	Multicast_TriggerLocalHitstop(HitstopDur, 0.05f);

	if (NewHealth <= 0.f)
	{
		HandleDeath();
	}
}

void AActionBossCharacter::EnterPostureBroken()
{
	if (!HasAuthority() || IsDead())
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(PhaseTimerHandle);
	GetWorldTimerManager().ClearTimer(SecondHitTimerHandle);

	CurrentPhase = EBossActionPhase::PostureBroken;
	CurrentPattern = EBossAttackPattern::None;

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->AddLooseGameplayTag(ActionGameplayTags::State_PostureBroken);
	}

	Multicast_PlayPostureBrokenFX();

	// Remain execute-able for 5.0 seconds unless locked by a player
	GetWorldTimerManager().SetTimer(PhaseTimerHandle, [this]()
	{
		if (CurrentPhase == EBossActionPhase::PostureBroken && ExecutingPlayer == nullptr)
		{
			CurrentPhase = EBossActionPhase::Idle;
			NextAttackCooldown = 1.0f;
			if (AttributeSet)
			{
				AttributeSet->SetPosture(AttributeSet->GetMaxPosture() * 0.45f);
			}
			if (AbilitySystemComponent)
			{
				AbilitySystemComponent->RemoveLooseGameplayTag(ActionGameplayTags::State_PostureBroken);
			}
		}
	}, 5.0f, false);
}

bool AActionBossCharacter::Server_TryLockExecution(AActionGame_prototypeCharacter* Executor)
{
	if (!HasAuthority() || !Executor || IsDead())
	{
		return false;
	}

	// Server-Authoritative 1-Player Lock: only first player succeeds
	if (CurrentPhase != EBossActionPhase::PostureBroken || ExecutingPlayer != nullptr)
	{
		return false;
	}

	GetWorldTimerManager().ClearTimer(PhaseTimerHandle);
	ExecutingPlayer = Executor;
	CurrentPhase = EBossActionPhase::BeingExecuted;

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->AddLooseGameplayTag(ActionGameplayTags::State_Executing);
	}

	// Deal heavy execution impact after short dramatic beat (other party members can still attack freely)
	GetWorldTimerManager().SetTimer(PhaseTimerHandle, this, &AActionBossCharacter::FinishExecution, 0.85f, false);
	return true;
}

void AActionBossCharacter::FinishExecution()
{
	if (!HasAuthority())
	{
		return;
	}

	if (AttributeSet)
	{
		const float NewHP = FMath::Clamp(AttributeSet->GetHealth() - 250.f, 0.f, AttributeSet->GetMaxHealth());
		AttributeSet->SetHealth(NewHP);
		AttributeSet->SetPosture(0.f);
	}

	Multicast_TriggerLocalHitstop(0.06f, 0.05f);

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->RemoveLooseGameplayTag(ActionGameplayTags::State_PostureBroken);
		AbilitySystemComponent->RemoveLooseGameplayTag(ActionGameplayTags::State_Executing);
	}

	if (ExecutingPlayer)
	{
		ExecutingPlayer->Server_OnExecutionFinished();
		ExecutingPlayer = nullptr;
	}

	if (AttributeSet && AttributeSet->GetHealth() <= 0.f)
	{
		HandleDeath();
	}
	else
	{
		CurrentPhase = EBossActionPhase::Idle;
		NextAttackCooldown = 1.6f;
	}
}

void AActionBossCharacter::HandleDeath()
{
	CurrentPhase = EBossActionPhase::Dead;
	CurrentPattern = EBossAttackPattern::None;
	ExecutingPlayer = nullptr;
	GetWorldTimerManager().ClearAllTimersForObject(this);
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetActorRotation(FRotator(0.f, GetActorRotation().Yaw, 85.f));

	// Respawn boss after 6 seconds in prototype arena so user can keep testing
	GetWorldTimerManager().SetTimer(PhaseTimerHandle, [this]()
	{
		if (HasAuthority() && AttributeSet)
		{
			AttributeSet->SetHealth(AttributeSet->GetMaxHealth());
			AttributeSet->SetPosture(0.f);
			CurrentPhase = EBossActionPhase::Idle;
			GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			SetActorRotation(FRotator(0.f, GetActorRotation().Yaw, 0.f));
			NextAttackCooldown = 2.0f;
		}
	}, 6.0f, false);
}

void AActionBossCharacter::Server_SetPostureRecoveryPaused(float DurationSeconds)
{
	if (HasAuthority())
	{
		PostureRecoveryPausedUntil = FMath::Max(PostureRecoveryPausedUntil, GetWorld()->GetTimeSeconds() + DurationSeconds);
	}
}

void AActionBossCharacter::Multicast_TriggerLocalHitstop_Implementation(float Duration, float TimeDilation)
{
	CustomTimeDilation = TimeDilation;
	GetWorldTimerManager().SetTimer(HitstopTimerHandle, [this]()
	{
		CustomTimeDilation = 1.0f;
	}, Duration, false);
}

void AActionBossCharacter::Multicast_PlayTelegraphFX_Implementation(EBossAttackPattern Pattern, FVector TargetDir)
{
	// Play real 3D combat montage with slow Anticipation play rate (ANIMATION_GUIDE PlayRate curve)
	if (UAnimInstance* AnimInst = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		UAnimMontage* ChosenMontage = (Pattern == EBossAttackPattern::FastDoubleSlash) ? DoubleSlashMontage.Get() : OverheadMontage.Get();
		if (ChosenMontage)
		{
			AnimInst->Montage_Play(ChosenMontage, 0.52f);
		}
	}

	const FVector Loc = GetActorLocation() + FVector(0.f, 0.f, 25.f);
	const FRotator AimRot = TargetDir.Rotation();
	if (Pattern == EBossAttackPattern::RedThrust)
	{
		// Intense Crimson Red ground corridor + glowing warning orb (zero debug wireframes!)
		AActionVFXActor::SpawnCombatVFX(GetWorld(), Loc, AimRot, EActionVFXKind::RedTelegraph, FLinearColor(1.f, 0.06f, 0.06f), 0.78f, 1.0f, false);
		if (RedWarningSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, RedWarningSound, Loc, 1.0f, FMath::FRandRange(0.95f, 1.05f));
		}
	}
	else
	{
		// Deflectable normal attack: gleaming Gold / Silver glint
		const FLinearColor ArcColor = (Pattern == EBossAttackPattern::SlowOverhead) ? FLinearColor(1.f, 0.78f, 0.22f) : FLinearColor(0.85f, 0.92f, 1.f);
		AActionVFXActor::SpawnCombatVFX(GetWorld(), Loc + FVector(0.f, 0.f, 70.f), AimRot, EActionVFXKind::DeflectClash, ArcColor, 0.35f, 0.55f, false);
	}
}

void AActionBossCharacter::Multicast_PlayStrikeFX_Implementation(EBossAttackPattern Pattern, FVector StrikeOrigin, FVector StrikeDir)
{
	// Snap montage play rate fast during Active strike (ANIMATION_GUIDE PlayRate curve)
	if (UAnimInstance* AnimInst = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		if (UAnimMontage* ActiveM = AnimInst->GetCurrentActiveMontage())
		{
			AnimInst->Montage_SetPlayRate(ActiveM, 1.65f);
		}
	}

	const bool bIsRed = (Pattern == EBossAttackPattern::RedThrust);
	const FLinearColor Color = bIsRed ? FLinearColor(1.f, 0.08f, 0.08f) : FLinearColor(1.f, 0.85f, 0.45f);
	AActionVFXActor::SpawnCombatVFX(GetWorld(), StrikeOrigin + FVector(0.f, 0.f, 20.f), StrikeDir.Rotation(), EActionVFXKind::SlashArc, Color, 0.22f, bIsRed ? 1.5f : 1.25f, true);

	if (SwingSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, SwingSound, StrikeOrigin, 1.0f, FMath::FRandRange(0.95f, 1.05f));
	}
}

void AActionBossCharacter::Multicast_PlayPostureBrokenFX_Implementation()
{
	AActionVFXActor::SpawnCombatVFX(GetWorld(), GetActorLocation() + FVector(0.f, 0.f, 10.f), FRotator::ZeroRotator, EActionVFXKind::GroundRing, FLinearColor(1.f, 0.76f, 0.08f), 0.75f, 1.4f, true);
}
