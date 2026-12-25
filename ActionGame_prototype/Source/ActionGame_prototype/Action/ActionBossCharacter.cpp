#include "Action/ActionBossCharacter.h"
#include "Action/ActionAbilitySystemComponent.h"
#include "Action/ActionAttributeSet.h"
#include "Action/ActionGameplayTags.h"
#include "Action/ActionVFXActor.h"
#include "Action/ActionTelegraphDecal.h"
#include "Action/ActionCombatWidget.h"
#include "Action/ActionProjectile.h"
#include "Action/ActionHD2DSpriteComponent.h"
#include "Action/ActionPhysicalHitComponent.h"
#include "ActionGame_prototypeCharacter.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"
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

	// Towering AAA Paragon Greystone Dragonlord Boss (full skeletal armor, sword, shield, flowing cloth cape!)
	GetCapsuleComponent()->InitCapsuleSize(55.f, 120.f);
	SetActorScale3D(FVector(1.32f, 1.32f, 1.32f));

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->MaxWalkSpeed = 300.f;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 420.f, 0.f);

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> GreystoneMesh(TEXT("/Game/ParagonGreystone/Characters/Heroes/Greystone/Skins/Dragonlord/Meshes/Greystone_Dragonlord.Greystone_Dragonlord"));
	if (GreystoneMesh.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(GreystoneMesh.Object);
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -120.f));
		GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	}
	static ConstructorHelpers::FClassFinder<UAnimInstance> GreystoneAnimBP(TEXT("/Game/ParagonGreystone/Characters/Heroes/Greystone/Greystone_AnimBlueprint"));
	if (GreystoneAnimBP.Succeeded())
	{
		GetMesh()->SetAnimInstanceClass(GreystoneAnimBP.Class);
	}

	// AAA Paragon Greystone Combat Montages (prefer M1/M2 AnimNotifyState-synced copies when present)
	static ConstructorHelpers::FObjectFinder<UAnimMontage> M2DoubleA(TEXT("/Game/CombatGym/Animations/AM_Boss_DoubleSlashA_M2.AM_Boss_DoubleSlashA_M2"));
	static ConstructorHelpers::FObjectFinder<UAnimMontage> PrimaryA(TEXT("/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Attack_PrimaryA_Montage.Attack_PrimaryA_Montage"));
	DoubleSlashMontageA = M2DoubleA.Succeeded() ? M2DoubleA.Object : (PrimaryA.Succeeded() ? PrimaryA.Object : nullptr);

	static ConstructorHelpers::FObjectFinder<UAnimMontage> M2DoubleB(TEXT("/Game/CombatGym/Animations/AM_Boss_DoubleSlashB_M2.AM_Boss_DoubleSlashB_M2"));
	static ConstructorHelpers::FObjectFinder<UAnimMontage> PrimaryB(TEXT("/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Attack_PrimaryB_Montage.Attack_PrimaryB_Montage"));
	DoubleSlashMontageB = M2DoubleB.Succeeded() ? M2DoubleB.Object : (PrimaryB.Succeeded() ? PrimaryB.Object : nullptr);

	static ConstructorHelpers::FObjectFinder<UAnimMontage> M1Overhead(TEXT("/Game/CombatGym/Animations/AM_Boss_Overhead_M1.AM_Boss_Overhead_M1"));
	static ConstructorHelpers::FObjectFinder<UAnimMontage> M2RedThrust(TEXT("/Game/CombatGym/Animations/AM_Boss_RedThrust_M2.AM_Boss_RedThrust_M2"));
	static ConstructorHelpers::FObjectFinder<UAnimMontage> PrimaryC(TEXT("/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Attack_PrimaryC_Montage.Attack_PrimaryC_Montage"));
	OverheadMontage = M1Overhead.Succeeded() ? M1Overhead.Object : (PrimaryC.Succeeded() ? PrimaryC.Object : nullptr);
	RedThrustMontage = M2RedThrust.Succeeded() ? M2RedThrust.Object : (PrimaryC.Succeeded() ? PrimaryC.Object : nullptr);

	static ConstructorHelpers::FObjectFinder<UAnimSequence> StunSeq(TEXT("/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Stun_Idle.Stun_Idle"));
	if (StunSeq.Succeeded()) StaggerAnimSequence = StunSeq.Object;

	static ConstructorHelpers::FObjectFinder<UAnimSequence> DeathSeq(TEXT("/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Death.Death"));
	if (DeathSeq.Succeeded()) DeathAnimSequence = DeathSeq.Object;

	// AAA Paragon Greystone VFX & Audio
	static ConstructorHelpers::FObjectFinder<UParticleSystem> SmashFX(TEXT("/Game/ParagonGreystone/FX/Particles/Greystone/Abilities/LeapAOE/FX/P_Greystone_LeapAOE_GroundSmash.P_Greystone_LeapAOE_GroundSmash"));
	if (SmashFX.Succeeded()) GroundSmashVFX = SmashFX.Object;

	static ConstructorHelpers::FObjectFinder<UParticleSystem> SwipeFX(TEXT("/Game/ParagonGreystone/FX/Particles/Greystone/Abilities/ClearAPath/FX/P_Greystone_ClearAPath_Swipe.P_Greystone_ClearAPath_Swipe"));
	if (SwipeFX.Succeeded()) SlashSwipeVFX = SwipeFX.Object;

	static ConstructorHelpers::FObjectFinder<UParticleSystem> SparkFX(TEXT("/Game/ParagonGreystone/FX/Particles/Greystone/Abilities/Primary/FX/P_Greystone_Primary_Sparks.P_Greystone_Primary_Sparks"));
	if (SparkFX.Succeeded()) SparksVFX = SparkFX.Object;

	static ConstructorHelpers::FObjectFinder<USoundBase> RedSfx(TEXT("/Game/HighResArt/Audio/SFX_RedWarning.SFX_RedWarning"));
	if (RedSfx.Succeeded()) RedWarningSound = RedSfx.Object;

	static ConstructorHelpers::FObjectFinder<USoundBase> SwingSfx(TEXT("/Game/ParagonGreystone/Audio/Cues/Greystone_Effort_Swing.Greystone_Effort_Swing"));
	if (SwingSfx.Succeeded()) SwingSound = SwingSfx.Object;

	static ConstructorHelpers::FObjectFinder<USoundBase> DeathSfx(TEXT("/Game/ParagonGreystone/Audio/Cues/Greystone_Effort_Death.Greystone_Effort_Death"));
	if (DeathSfx.Succeeded()) DeathSound = DeathSfx.Object;

	// Dynamic Telegraph Light (crimson / gold rim highlight)
	TelegraphLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("TelegraphLight"));
	TelegraphLight->SetupAttachment(RootComponent);
	TelegraphLight->SetRelativeLocation(FVector(40.f, 0.f, 75.f));
	TelegraphLight->SetIntensity(0.f);
	TelegraphLight->SetAttenuationRadius(380.f);

	// Optional HD-2D Pixel Sprite Billboard (activated only when launched with -HD2DMode)
	HD2DSprite = CreateDefaultSubobject<UActionHD2DSpriteComponent>(TEXT("HD2DSprite"));
	HD2DSprite->SetupAttachment(RootComponent);

	// M3 Physical Animation upper-body hit & parry recoil
	PhysicalHitComp = CreateDefaultSubobject<UActionPhysicalHitComponent>(TEXT("PhysicalHitComp"));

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

	if (UAnimMontage* CustomOverhead = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/CombatGym/Animations/AM_Boss_Overhead_M1.AM_Boss_Overhead_M1")))
	{
		OverheadMontage = CustomOverhead;
	}
	if (UAnimMontage* CustomDoubleA = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/CombatGym/Animations/AM_Boss_DoubleSlashA_M2.AM_Boss_DoubleSlashA_M2")))
	{
		DoubleSlashMontageA = CustomDoubleA;
	}
	if (UAnimMontage* CustomDoubleB = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/CombatGym/Animations/AM_Boss_DoubleSlashB_M2.AM_Boss_DoubleSlashB_M2")))
	{
		DoubleSlashMontageB = CustomDoubleB;
	}
	if (UAnimMontage* CustomRed = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/CombatGym/Animations/AM_Boss_RedThrust_M2.AM_Boss_RedThrust_M2")))
	{
		RedThrustMontage = CustomRed;
	}
	if (!ParriedMontage)
	{
		ParriedMontage = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/NetherworldPolish/Animations/AM_Boss_Parried.AM_Boss_Parried"));
	}

	if (PhysicalHitComp && GetMesh())
	{
		PhysicalHitComp->InitializeForMesh(GetMesh(), TEXT("spine_01"));
	}

	if (UActionHD2DSpriteComponent::IsHD2DModeActive() && HD2DSprite && GetMesh())
	{
		HD2DSprite->InitializeHD2D(GetMesh(), 144, 385.f, 340.f, 14.f, 10.f, 1.95f);
	}

	// Phase 0: Load Data-Driven Boss Config & Pattern Table (with safe fallback if not yet imported)
	if (!BossConfigData)
	{
		BossConfigData = LoadObject<UActionCharacterConfigDataAsset>(nullptr, TEXT("/Game/Data/DA_Boss_GreatswordKnight.DA_Boss_GreatswordKnight"));
	}
	if (!BossPatternTable)
	{
		BossPatternTable = BossConfigData && BossConfigData->BossPatternDataTable
			? BossConfigData->BossPatternDataTable.Get()
			: LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_BossPatterns.DT_BossPatterns"));
	}

	if (BossConfigData)
	{
		DisplayName = BossConfigData->DisplayName;
		bIsBoss = BossConfigData->bIsBoss;
		GetCharacterMovement()->MaxWalkSpeed = BossConfigData->MoveSpeed;
		PostureDecayRate = BossConfigData->PostureDecayRate;
		PostureDecayDelay = BossConfigData->PostureDecayDelay;
	}

	if (HasAuthority() && AttributeSet)
	{
		const float InitHP = BossConfigData ? BossConfigData->MaxHealth : 600.f;
		const float InitPosture = BossConfigData ? BossConfigData->MaxPosture : 100.f;
		AttributeSet->InitMaxHealth(InitHP);
		AttributeSet->InitHealth(InitHP);
		AttributeSet->InitMaxPosture(InitPosture);
		AttributeSet->InitPosture(0.f);
		AttributeSet->InitMaxSoul(0.f);
		AttributeSet->InitSoul(0.f);
	}

	if (BossArchetype != EActionBossArchetype::GreatswordKnight)
	{
		ConfigureBossArchetype(BossArchetype);
	}
}

void AActionBossCharacter::ConfigureBossArchetype(EActionBossArchetype InArchetype)
{
	BossArchetype = InArchetype;
	if (BossArchetype == EActionBossArchetype::AshenLancer)
	{
		DisplayName = FText::FromString(TEXT("ASHEN LANCER"));
		SetActorScale3D(FVector(1.20f, 1.20f, 1.20f));
		GetCharacterMovement()->MaxWalkSpeed = 385.f;
		if (HasAuthority() && AttributeSet)
		{
			AttributeSet->InitMaxHealth(520.f);
			AttributeSet->InitHealth(520.f);
			AttributeSet->InitMaxPosture(90.f);
			AttributeSet->InitPosture(0.f);
		}
	}
	else if (BossArchetype == EActionBossArchetype::AbyssalHighPriest)
	{
		DisplayName = FText::FromString(TEXT("ABYSSAL HIGH PRIEST"));
		SetActorScale3D(FVector(1.38f, 1.38f, 1.38f));
		GetCharacterMovement()->MaxWalkSpeed = 320.f;
		if (HasAuthority() && AttributeSet)
		{
			AttributeSet->InitMaxHealth(750.f);
			AttributeSet->InitHealth(750.f);
			AttributeSet->InitMaxPosture(110.f);
			AttributeSet->InitPosture(0.f);
		}
	}
	else
	{
		DisplayName = FText::FromString(TEXT("GREATSWORD KNIGHT"));
		SetActorScale3D(FVector(1.32f, 1.32f, 1.32f));
		GetCharacterMovement()->MaxWalkSpeed = 300.f;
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

	// Posture slow recovery using Data-Driven delay & rate (paused during player Resonance R)
	const float Now = GetWorld()->GetTimeSeconds();
	if (CurrentPhase != EBossActionPhase::PostureBroken &&
		CurrentPhase != EBossActionPhase::BeingExecuted &&
		Now > LastHitOrDeflectTime + PostureDecayDelay &&
		Now > PostureRecoveryPausedUntil &&
		AttributeSet && AttributeSet->GetPosture() > 0.f)
	{
		AttributeSet->SetPosture(FMath::Max(0.f, AttributeSet->GetPosture() - PostureDecayRate * DeltaTime));
	}

	// Phase 1 Feel: Smoothly track player only during first TrackingLockRatio of WindUp, then lock facing!
	if (CurrentPhase == EBossActionPhase::WindUp)
	{
		WindUpElapsed += DeltaTime;
		if (WindUpElapsed < ActivePatternData.WindUpTime * ActivePatternData.TrackingLockRatio)
		{
			if (AActionGame_prototypeCharacter* Target = FindNearestLivingPlayer())
			{
				FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
				ToTarget.Z = 0.f;
				if (!ToTarget.IsNearlyZero())
				{
					SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.f, ToTarget.Rotation().Yaw, 0.f), DeltaTime, 7.5f));
				}
			}
		}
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

float AActionBossCharacter::GetPostureRecoveryDelayRemaining() const
{
	if (!GetWorld()) return 0.f;
	const float Now = GetWorld()->GetTimeSeconds();
	const float NormalReady = LastHitOrDeflectTime + PostureDecayDelay;
	const float EffectiveReady = FMath::Max(NormalReady, PostureRecoveryPausedUntil);
	return FMath::Max(0.f, EffectiveReady - Now);
}

void AActionBossCharacter::SetAIEnabled(bool bEnable)
{
	bAIEnabled = bEnable;
	if (!bAIEnabled && GetCharacterMovement())
	{
		GetCharacterMovement()->StopMovementImmediately();
	}
}

void AActionBossCharacter::SyncPhaseGameplayTags()
{
	if (!AbilitySystemComponent) return;

	auto SetTagState = [this](const FGameplayTag& Tag, bool bShouldHave)
	{
		const bool bHas = AbilitySystemComponent->HasMatchingGameplayTag(Tag);
		if (bShouldHave && !bHas)
		{
			AbilitySystemComponent->AddLooseGameplayTag(Tag);
		}
		else if (!bShouldHave && bHas)
		{
			AbilitySystemComponent->RemoveLooseGameplayTag(Tag);
		}
	};

	SetTagState(ActionGameplayTags::Boss_State_Windup, CurrentPhase == EBossActionPhase::WindUp);
	SetTagState(ActionGameplayTags::Boss_State_Active, CurrentPhase == EBossActionPhase::Active);
	SetTagState(ActionGameplayTags::Boss_State_Groggy, CurrentPhase == EBossActionPhase::PostureBroken);
	SetTagState(ActionGameplayTags::State_PostureBroken, CurrentPhase == EBossActionPhase::PostureBroken);
	SetTagState(ActionGameplayTags::State_Executing, CurrentPhase == EBossActionPhase::BeingExecuted);
}

void AActionBossCharacter::ForceStartPattern(EBossAttackPattern Pattern)
{
	if (!HasAuthority() || Pattern == EBossAttackPattern::None)
	{
		return;
	}

	if (IsDead())
	{
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		Multicast_PlayDeathState(false);
	}

	GetWorldTimerManager().ClearTimer(PhaseTimerHandle);
	GetWorldTimerManager().ClearTimer(SecondHitTimerHandle);
	ExecutingPlayer = nullptr;
	if (UAnimInstance* AnimInst = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		AnimInst->Montage_Stop(0.05f);
	}
	CurrentPhase = EBossActionPhase::Idle;
	SyncPhaseGameplayTags();
	StartPattern(Pattern);
}

void AActionBossCharacter::Notify_PostureModifiedFromGAS()
{
	if (HasAuthority() && GetWorld())
	{
		LastHitOrDeflectTime = GetWorld()->GetTimeSeconds();
	}
}

void AActionBossCharacter::TriggerPostureBrokenFromGAS()
{
	if (!HasAuthority() || IsDead()) return;
	if (CurrentPhase == EBossActionPhase::PostureBroken || CurrentPhase == EBossActionPhase::BeingExecuted)
	{
		return;
	}
	LastHitOrDeflectTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	EnterPostureBroken();
}

void AActionBossCharacter::ResetBossCombatState(const FTransform& ResetTransform)
{
	if (!HasAuthority()) return;

	GetWorldTimerManager().ClearAllTimersForObject(this);
	ExecutingPlayer = nullptr;
	CurrentPattern = EBossAttackPattern::None;
	CurrentPhase = EBossActionPhase::Idle;
	WindUpElapsed = 0.f;
	bStrikeFiredByNotify = false;
	NextAttackCooldown = 1.5f;
	PostureRecoveryPausedUntil = 0.f;
	LastHitOrDeflectTime = -100.f;
	CustomTimeDilation = 1.0f;

	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	Multicast_PlayDeathState(false);

	if (UAnimInstance* AnimInst = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		AnimInst->Montage_Stop(0.05f);
	}

	SetActorTransform(ResetTransform, false, nullptr, ETeleportType::TeleportPhysics);
	SyncPhaseGameplayTags();
}

void AActionBossCharacter::UpdateSwordVisualPose(float DeltaTime)
{
	// Tasteful rim highlight light (weapon & helmet now follow real skeletal hand_r & head bones!)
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

	if (HD2DSprite && UActionHD2DSpriteComponent::IsHD2DModeActive())
	{
		if (CurrentPhase == EBossActionPhase::PostureBroken)
		{
			HD2DSprite->SetVisualHighlight(FLinearColor(1.08f, 0.98f, 0.82f), FLinearColor(0.45f, 0.32f, 0.06f), 0.48f);
		}
		else if ((CurrentPhase == EBossActionPhase::WindUp || CurrentPhase == EBossActionPhase::Active) && CurrentPattern == EBossAttackPattern::RedThrust)
		{
			HD2DSprite->SetVisualHighlight(FLinearColor(1.20f, 0.72f, 0.72f), FLinearColor(0.85f, 0.06f, 0.06f), 0.52f);
		}
		else
		{
			HD2DSprite->SetVisualHighlight(FLinearColor::White, FLinearColor::Black, 0.40f);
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
	if (!bAIEnabled || CurrentPhase != EBossActionPhase::Idle)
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

	// Abyssal High Priest Phase 2 (<= 50% HP): fire deflectable Abyssal Bolts + Crimson Hazard Ring!
	if (BossArchetype == EActionBossArchetype::AbyssalHighPriest && AttributeSet &&
		(AttributeSet->GetHealth() <= AttributeSet->GetMaxHealth() * 0.50f) && NextAttackCooldown <= 0.f && Dist <= 900.f)
	{
		NextAttackCooldown = 2.6f;
		const FVector Origin = GetActorLocation() + FVector(0.f, 0.f, 40.f);
		const FVector Dir = ToTarget.GetSafeNormal();
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AActionProjectile* Bolt = GetWorld()->SpawnActor<AActionProjectile>(AActionProjectile::StaticClass(), Origin + Dir * 90.f, Dir.Rotation(), P))
		{
			Bolt->InitProjectile(this, Dir, 920.f, 24.f, 22.f, false, FLinearColor(0.68f, 0.16f, 1.f));
		}
		AActionVFXActor::SpawnCombatVFX(GetWorld(), Target->GetActorLocation(), FRotator::ZeroRotator, EActionVFXKind::RedTelegraph, FLinearColor(1.f, 0.08f, 0.12f), 0.85f, 1.15f, false);
		StartPattern(EBossAttackPattern::SlowOverhead);
		return;
	}

	// Natural distance-aware AI pattern transitions (M2 Vertical Slice + M4 Boss Archetypes)
	const float ThrustTriggerRange = (BossArchetype == EActionBossArchetype::AshenLancer) ? 560.f : 470.f;
	if (Dist > 335.f && Dist <= ThrustTriggerRange && NextAttackCooldown <= 0.f && (PatternCycleIndex % 3 != 2))
	{
		// Mid-range gap closer: lunge forward with Unblockable Red Thrust
		PatternCycleIndex++;
		StartPattern(EBossAttackPattern::RedThrust);
	}
	else if (Dist <= 345.f && NextAttackCooldown <= 0.f)
	{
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

const FActionBossPatternRow* AActionBossCharacter::GetPatternRow(EBossAttackPattern Pattern) const
{
	if (!BossPatternTable) return nullptr;
	FName RowName = NAME_None;
	if (Pattern == EBossAttackPattern::SlowOverhead) RowName = TEXT("SlowOverhead");
	else if (Pattern == EBossAttackPattern::FastDoubleSlash) RowName = TEXT("FastDoubleSlash");
	else if (Pattern == EBossAttackPattern::RedThrust) RowName = TEXT("RedThrust");
	return RowName != NAME_None ? BossPatternTable->FindRow<FActionBossPatternRow>(RowName, TEXT("BossPattern")) : nullptr;
}

void AActionBossCharacter::Notify_TriggerBossStrike(bool bIsSecondHit)
{
	if (!HasAuthority() || bStrikeFiredByNotify) return;
	bStrikeFiredByNotify = true;
	GetWorldTimerManager().ClearTimer(PhaseTimerHandle);
	ExecutePatternStrike(bIsSecondHit);
}

bool AActionBossCharacter::GetSwordBladeSegment(FVector& OutBladeBase, FVector& OutBladeTip) const
{
	if (USkeletalMeshComponent* SkelMesh = GetMesh())
	{
		if (SkelMesh->DoesSocketExist(TEXT("FX_Sword_Bottom")))
		{
			OutBladeBase = SkelMesh->GetSocketLocation(TEXT("FX_Sword_Bottom"));
			if (SkelMesh->DoesSocketExist(TEXT("FX_Sword_BeyondTip")))
			{
				OutBladeTip = SkelMesh->GetSocketLocation(TEXT("FX_Sword_BeyondTip"));
				return true;
			}
			if (SkelMesh->DoesSocketExist(TEXT("FX_Sword_Top")))
			{
				OutBladeTip = SkelMesh->GetSocketLocation(TEXT("FX_Sword_Top"));
				return true;
			}
		}
	}

	const FVector Origin = GetActorLocation() + FVector(0.f, 0.f, 45.f);
	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	OutBladeBase = Origin + Forward * 40.f;
	OutBladeTip = Origin + Forward * FMath::Max(220.f, ActivePatternData.StrikeRange);
	return false;
}

void AActionBossCharacter::Notify_OnAnimPhaseBegin(FGameplayTag PhaseTag, bool bIsActiveStrikeWindow, bool bIsSecondHit)
{
	if (IsDead() || CurrentPhase == EBossActionPhase::PostureBroken || CurrentPhase == EBossActionPhase::BeingExecuted)
	{
		return;
	}

	if (bIsActiveStrikeWindow)
	{
		bStrikeFiredByNotify = true;
		bAnimNotifyStrikeWindowOpen = true;
		HitPlayersThisSwing.Empty();

		if (HasAuthority())
		{
			GetWorldTimerManager().ClearTimer(PhaseTimerHandle);
			CurrentPhase = EBossActionPhase::Active;
			SyncPhaseGameplayTags();

			const FVector Origin = GetActorLocation();
			const FVector Forward = GetActorForwardVector();
			if (ActivePatternData.LungeSpeed > 1.f)
			{
				LaunchCharacter(Forward * ActivePatternData.LungeSpeed + FVector(0.f, 0.f, 80.f), true, false);
			}
			Multicast_PlayStrikeFX(CurrentPattern, Origin, Forward);
		}
		else if (AbilitySystemComponent && PhaseTag.IsValid())
		{
			AbilitySystemComponent->AddLooseGameplayTag(PhaseTag);
		}

		// Snap Montage PlayRate to ActivePlayRate (e.g. 1.70x -> exact 0.10s active frame sweep)
		if (UAnimInstance* AnimInst = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
		{
			if (UAnimMontage* ActiveM = AnimInst->GetCurrentActiveMontage())
			{
				AnimInst->Montage_SetPlayRate(ActiveM, FMath::Max(0.25f, ActivePatternData.ActivePlayRate));
			}
		}

		// Perform immediate first-frame blade sweep check
		Notify_TickActiveBladeSweep(0.f, bIsSecondHit);
	}
	else
	{
		// Wind-Up AnimNotifyState started: sync Windup GAS tag & WindUpPlayRate (e.g. 0.55x -> exact 0.70s windup)
		if (HasAuthority())
		{
			CurrentPhase = EBossActionPhase::WindUp;
			SyncPhaseGameplayTags();
		}
		else if (AbilitySystemComponent && PhaseTag.IsValid())
		{
			AbilitySystemComponent->AddLooseGameplayTag(PhaseTag);
		}

		if (UAnimInstance* AnimInst = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
		{
			if (UAnimMontage* ActiveM = AnimInst->GetCurrentActiveMontage())
			{
				AnimInst->Montage_SetPlayRate(ActiveM, FMath::Max(0.20f, ActivePatternData.WindUpPlayRate));
			}
		}
	}
}

void AActionBossCharacter::Notify_TickActiveBladeSweep(float FrameDeltaTime, bool bIsSecondHit)
{
	if (!HasAuthority() || !bAnimNotifyStrikeWindowOpen)
	{
		return;
	}
	if (CurrentPhase != EBossActionPhase::Active || IsDead())
	{
		return;
	}

	FVector BladeBase, BladeTip;
	GetSwordBladeSegment(BladeBase, BladeTip);

	const FVector Origin = GetActorLocation();
	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	const bool bIsRedThrust = ActivePatternData.bUnblockable || (CurrentPattern == EBossAttackPattern::RedThrust);
	const float StrikeRange = ActivePatternData.StrikeRange;
	const float HealthDmg = (bIsSecondHit && ActivePatternData.SecondHitHealthDamage > 0.f) ? ActivePatternData.SecondHitHealthDamage : ActivePatternData.HealthDamage;
	const float PostureDmg = ActivePatternData.PostureDamageOnGuard;
	const float DeflectPostureOnBoss = ActivePatternData.DeflectBossPostureDamage;

	TArray<AActor*> Players;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionGame_prototypeCharacter::StaticClass(), Players);
	for (AActor* Actor : Players)
	{
		AActionGame_prototypeCharacter* Player = Cast<AActionGame_prototypeCharacter>(Actor);
		if (!Player || Player->IsDowned() || HitPlayersThisSwing.Contains(Player))
		{
			continue;
		}

		const FVector PlayerCenter = Player->GetActorLocation();
		const FVector ClosestOnBlade = FMath::ClosestPointOnSegment(PlayerCenter, BladeBase, BladeTip);
		const float BladeDist2D = FVector::Dist2D(PlayerCenter, ClosestOnBlade);
		const float DistFromBoss = FVector::Dist2D(Origin, PlayerCenter);
		const FVector ToPlayerDir = (PlayerCenter - Origin).GetSafeNormal2D();

		// Hit if real 3D blade segment sweeps player capsule (radius 115uu) OR inside close-range frontal arc
		const bool bBladeHit = (BladeDist2D <= 115.f);
		const bool bFrontalArcHit = (DistFromBoss <= StrikeRange && FVector::DotProduct(Forward, ToPlayerDir) >= ActivePatternData.MinAimDot);

		if (bBladeHit || bFrontalArcHit)
		{
			HitPlayersThisSwing.Add(Player);
			const bool bWasDeflected = Player->Server_ReceiveEnemyAttack(this, HealthDmg, PostureDmg, bIsRedThrust);
			if (bWasDeflected)
			{
				Server_ApplyCombatHit(Player, 0.f, DeflectPostureOnBoss, true);
			}
		}
	}
}

void AActionBossCharacter::Notify_OnAnimPhaseEnd(FGameplayTag PhaseTag, bool bIsActiveStrikeWindow)
{
	if (!bIsActiveStrikeWindow)
	{
		if (!HasAuthority() && AbilitySystemComponent && PhaseTag.IsValid())
		{
			AbilitySystemComponent->RemoveLooseGameplayTag(PhaseTag);
		}
		return;
	}

	bAnimNotifyStrikeWindowOpen = false;
	HitPlayersThisSwing.Empty();

	// Restore follow-through playback rate to 1.0x
	if (UAnimInstance* AnimInst = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		if (UAnimMontage* ActiveM = AnimInst->GetCurrentActiveMontage())
		{
			AnimInst->Montage_SetPlayRate(ActiveM, 1.0f);
		}
	}

	if (HasAuthority() && CurrentPhase == EBossActionPhase::Active)
	{
		// M2 Pattern 2 (FastDoubleSlash) 2-hit rhythmic combo chain driven by AnimNotifyState!
		if (CurrentPattern == EBossAttackPattern::FastDoubleSlash && !bSecondHitDispatchedThisPattern && ActivePatternData.SecondHitDelay > 0.05f)
		{
			bSecondHitDispatchedThisPattern = true;
			bStrikeFiredByNotify = false;
			CurrentPhase = EBossActionPhase::WindUp;
			SyncPhaseGameplayTags();
			Multicast_PlaySecondSlashMontage();
			return;
		}

		CurrentPhase = EBossActionPhase::Recovery;
		SyncPhaseGameplayTags();

		GetWorldTimerManager().SetTimer(PhaseTimerHandle, [this]()
		{
			if (CurrentPhase == EBossActionPhase::Recovery)
			{
				CurrentPhase = EBossActionPhase::Idle;
				CurrentPattern = EBossAttackPattern::None;
				NextAttackCooldown = ActivePatternData.NextCooldown;
				SyncPhaseGameplayTags();
			}
		}, ActivePatternData.RecoveryTime, false);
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
	WindUpElapsed = 0.f;
	bStrikeFiredByNotify = false;
	bAnimNotifyStrikeWindowOpen = false;
	bSecondHitDispatchedThisPattern = false;
	HitPlayersThisSwing.Empty();
	SyncPhaseGameplayTags();

	// Pull exact timings, damage, range, and PlayRate from DT_BossPatterns (fallback defaults if absent)
	if (const FActionBossPatternRow* Row = GetPatternRow(Pattern))
	{
		ActivePatternData = *Row;
	}
	else
	{
		ActivePatternData = FActionBossPatternRow();
		if (Pattern == EBossAttackPattern::FastDoubleSlash)
		{
			ActivePatternData.WindUpTime = 0.48f;
			ActivePatternData.SecondHitDelay = 0.38f;
			ActivePatternData.HealthDamage = 18.f;
			ActivePatternData.SecondHitHealthDamage = 22.f;
			ActivePatternData.PostureDamageOnGuard = 18.f;
			ActivePatternData.DeflectBossPostureDamage = 24.f;
			ActivePatternData.WindUpPlayRate = 0.82f;
		}
		else if (Pattern == EBossAttackPattern::RedThrust)
		{
			ActivePatternData.WindUpTime = 0.80f;
			ActivePatternData.HealthDamage = 42.f;
			ActivePatternData.PostureDamageOnGuard = 36.f;
			ActivePatternData.DeflectBossPostureDamage = 0.f;
			ActivePatternData.StrikeRange = 440.f;
			ActivePatternData.MinAimDot = 0.62f;
			ActivePatternData.bUnblockable = true;
			ActivePatternData.LungeSpeed = 960.f;
		}
	}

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

	GetWorldTimerManager().SetTimer(PhaseTimerHandle, [this]()
	{
		if (!bStrikeFiredByNotify)
		{
			ExecutePatternStrike(false);
		}
	}, ActivePatternData.WindUpTime, false);
}

void AActionBossCharacter::ExecutePatternStrike(bool bIsSecondHit)
{
	if (!HasAuthority() || CurrentPhase == EBossActionPhase::PostureBroken || CurrentPhase == EBossActionPhase::BeingExecuted || IsDead())
	{
		return;
	}

	CurrentPhase = EBossActionPhase::Active;
	SyncPhaseGameplayTags();

	const FVector Origin = GetActorLocation();
	const FVector Forward = GetActorForwardVector();
	const bool bIsRedThrust = ActivePatternData.bUnblockable || (CurrentPattern == EBossAttackPattern::RedThrust);

	if (ActivePatternData.LungeSpeed > 1.f)
	{
		LaunchCharacter(Forward * ActivePatternData.LungeSpeed + FVector(0.f, 0.f, 80.f), true, false);
	}

	Multicast_PlayStrikeFX(CurrentPattern, Origin, Forward);

	const float StrikeRange = ActivePatternData.StrikeRange;
	const float MinDot = ActivePatternData.MinAimDot;
	const float HealthDmg = (bIsSecondHit && ActivePatternData.SecondHitHealthDamage > 0.f) ? ActivePatternData.SecondHitHealthDamage : ActivePatternData.HealthDamage;
	const float PostureDmg = ActivePatternData.PostureDamageOnGuard;
	const float DeflectPostureOnBoss = ActivePatternData.DeflectBossPostureDamage;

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
				Server_ApplyCombatHit(Player, 0.f, DeflectPostureOnBoss, true);
			}
		}
	}

	if (ActivePatternData.SecondHitDelay > 0.05f && !bIsSecondHit)
	{
		bStrikeFiredByNotify = false;
		GetWorldTimerManager().SetTimer(SecondHitTimerHandle, [this]()
		{
			ExecutePatternStrike(true);
		}, ActivePatternData.SecondHitDelay, false);
		return;
	}

	GetWorldTimerManager().SetTimer(PhaseTimerHandle, [this]()
	{
		if (CurrentPhase == EBossActionPhase::Active)
		{
			CurrentPhase = EBossActionPhase::Recovery;
			SyncPhaseGameplayTags();
			GetWorldTimerManager().SetTimer(PhaseTimerHandle, [this]()
			{
				if (CurrentPhase == EBossActionPhase::Recovery)
				{
					CurrentPhase = EBossActionPhase::Idle;
					CurrentPattern = EBossAttackPattern::None;
					NextAttackCooldown = ActivePatternData.NextCooldown;
					SyncPhaseGameplayTags();
				}
			}, ActivePatternData.RecoveryTime, false);
		}
	}, ActivePatternData.ActiveDuration, false);
}

void AActionBossCharacter::Server_ApplyCombatHit(AActor* Attacker, float HealthDamage, float PostureDamage, bool bIsDeflectCounter)
{
	if (!HasAuthority() || IsDead() || !AttributeSet)
	{
		return;
	}

	LastHitOrDeflectTime = GetWorld()->GetTimeSeconds();

	// Extra +25% damage if marked by Covenant Priest's Debuff.SoulMark
	const float MarkMult = (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(ActionGameplayTags::Debuff_SoulMark)) ? 1.25f : 1.0f;
	const float NewHealth = FMath::Clamp(AttributeSet->GetHealth() - HealthDamage * MarkMult, 0.f, AttributeSet->GetMaxHealth());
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

	// Local Hitstop (never GlobalTimeDilation) + M3 Physical Animation upper-body recoil + Floating Combat Numbers & Parried Recoil!
	const float HitstopDur = bIsDeflectCounter ? 0.06f : 0.03f;
	Multicast_TriggerLocalHitstop(HitstopDur, 0.05f);
	Multicast_PlayParriedRecoil(HealthDamage * MarkMult, PostureDamage, bIsDeflectCounter);
	if (PhysicalHitComp)
	{
		const FVector RecoilDir = Attacker ? (GetActorLocation() - Attacker->GetActorLocation()).GetSafeNormal2D() : -GetActorForwardVector();
		PhysicalHitComp->TriggerHitRecoil(RecoilDir, bIsDeflectCounter ? 2400.f : 1400.f, bIsDeflectCounter ? 0.52f : 0.34f, bIsDeflectCounter ? 0.30f : 0.20f);
	}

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
	SyncPhaseGameplayTags();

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
			SyncPhaseGameplayTags();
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
	SyncPhaseGameplayTags();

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
	SyncPhaseGameplayTags();
	GetWorldTimerManager().ClearAllTimersForObject(this);
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Play REAL 3D skeletal collapse death animation (NO more 85-degree sideways roll!)
	Multicast_PlayDeathState(true);
	OnBossDefeated.Broadcast(this);

	// Respawn boss after 6 seconds ONLY in sandbox/prototype mode (disabled in M4 Stage Campaign)
	if (bAutoRespawnOnDeath)
	{
		GetWorldTimerManager().SetTimer(PhaseTimerHandle, [this]()
		{
			if (HasAuthority() && AttributeSet)
			{
				AttributeSet->SetHealth(AttributeSet->GetMaxHealth());
				AttributeSet->SetPosture(0.f);
				CurrentPhase = EBossActionPhase::Idle;
				GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
				GetCharacterMovement()->SetMovementMode(MOVE_Walking);
				Multicast_PlayDeathState(false);
				NextAttackCooldown = 2.0f;
			}
		}, 6.0f, false);
	}
}

void AActionBossCharacter::Multicast_PlayDeathState_Implementation(bool bDeadNow)
{
	if (!GetMesh()) return;
	if (bDeadNow)
	{
		if (DeathAnimSequence)
		{
			GetMesh()->PlayAnimation(DeathAnimSequence, false);
		}
		if (DeathSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, DeathSound, GetActorLocation());
		}
	}
	else
	{
		GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	}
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
	// Play real AAA Greystone combat montage with Data-Driven WindUpPlayRate!
	if (UAnimInstance* AnimInst = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		UAnimMontage* ChosenMontage = OverheadMontage.Get();
		if (Pattern == EBossAttackPattern::FastDoubleSlash) ChosenMontage = DoubleSlashMontageA.Get();
		else if (Pattern == EBossAttackPattern::RedThrust) ChosenMontage = RedThrustMontage.Get();

		if (ChosenMontage)
		{
			const float StartRate = FMath::Max(0.25f, ActivePatternData.WindUpPlayRate);
			AnimInst->Montage_Play(ChosenMontage, StartRate);
		}
	}

	const FVector Loc = GetActorLocation() + FVector(0.f, 0.f, 25.f);
	const FRotator AimRot = TargetDir.Rotation();

	// Netherworld Covenant / Hades style Filling Ground Telegraph Decals (0% -> 100% synced to WindUpTime!)
	if (Pattern == EBossAttackPattern::RedThrust)
	{
		const FVector CorridorCenter = FVector(GetActorLocation().X, GetActorLocation().Y, 4.f) + TargetDir.GetSafeNormal2D() * 235.f;
		AActionTelegraphDecal::SpawnTelegraph(GetWorld(), CorridorCenter, AimRot, EActionTelegraphShape::LinearCorridor,
			FVector(470.f, 175.f, 0.f), FLinearColor(1.f, 0.06f, 0.08f), ActivePatternData.WindUpTime, this);
		if (RedWarningSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, RedWarningSound, Loc, 1.0f, FMath::FRandRange(0.95f, 1.05f));
		}
	}
	else if (Pattern == EBossAttackPattern::SlowOverhead)
	{
		const FVector CircleCenter(GetActorLocation().X, GetActorLocation().Y, 4.f);
		AActionTelegraphDecal::SpawnTelegraph(GetWorld(), CircleCenter, AimRot, EActionTelegraphShape::RadialCircle,
			FVector(ActivePatternData.StrikeRange, 0.f, 0.f), FLinearColor(1.f, 0.62f, 0.12f), ActivePatternData.WindUpTime, this);
	}
	else if (Pattern == EBossAttackPattern::FastDoubleSlash)
	{
		const FVector CircleCenter(GetActorLocation().X, GetActorLocation().Y, 4.f);
		AActionTelegraphDecal::SpawnTelegraph(GetWorld(), CircleCenter, AimRot, EActionTelegraphShape::RadialCircle,
			FVector(ActivePatternData.StrikeRange, 0.f, 0.f), FLinearColor(0.88f, 0.78f, 0.42f), ActivePatternData.WindUpTime, this);
	}
}

void AActionBossCharacter::Multicast_PlaySecondSlashMontage_Implementation()
{
	if (UAnimInstance* AnimInst = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		if (DoubleSlashMontageB)
		{
			AnimInst->Montage_Play(DoubleSlashMontageB, 0.90f);
		}
	}
}

void AActionBossCharacter::Multicast_PlayStrikeFX_Implementation(EBossAttackPattern Pattern, FVector StrikeOrigin, FVector StrikeDir)
{
	// Snap montage play rate fast during Active strike (ANIMATION_GUIDE PlayRate curve)
	if (UAnimInstance* AnimInst = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		if (Pattern == EBossAttackPattern::FastDoubleSlash && DoubleSlashMontageB)
		{
			AnimInst->Montage_Play(DoubleSlashMontageB, 1.45f);
		}
		else if (UAnimMontage* ActiveM = AnimInst->GetCurrentActiveMontage())
		{
			AnimInst->Montage_SetPlayRate(ActiveM, 1.65f);
		}
	}

	const bool bIsRed = (Pattern == EBossAttackPattern::RedThrust);
	if (HD2DSprite && UActionHD2DSpriteComponent::IsHD2DModeActive())
	{
		HD2DSprite->TriggerJuicePunch(bIsRed ? FLinearColor(0.90f, 0.08f, 0.08f) : FLinearColor(0.55f, 0.42f, 0.18f), 1.12f, 0.91f);
	}
	if (Pattern == EBossAttackPattern::SlowOverhead && GroundSmashVFX)
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), GroundSmashVFX, StrikeOrigin + StrikeDir * 145.f - FVector(0.f, 0.f, 95.f), StrikeDir.Rotation(), FVector(0.85f));
		AActionVFXActor::SpawnCombatVFX(GetWorld(), StrikeOrigin + StrikeDir * 155.f - FVector(0.f, 0.f, 80.f), StrikeDir.Rotation(), EActionVFXKind::StoneDebris, FLinearColor(1.f, 0.52f, 0.16f), 0.55f, 1.15f, false);
	}
	else if (SlashSwipeVFX)
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), SlashSwipeVFX, StrikeOrigin + StrikeDir * 90.f, StrikeDir.Rotation(), FVector(bIsRed ? 1.25f : 0.95f));
	}
	// M3 Anime-style Blade Smear Frame along boss strike arc
	AActionVFXActor::SpawnCombatVFX(GetWorld(), StrikeOrigin + FVector(0.f, 0.f, 35.f), StrikeDir.Rotation(), EActionVFXKind::BladeSmear,
		bIsRed ? FLinearColor(1.f, 0.08f, 0.08f) : FLinearColor(1.f, 0.86f, 0.45f), 0.14f, bIsRed ? 1.35f : 1.15f, false);

	if (SwingSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, SwingSound, StrikeOrigin, 1.0f, FMath::FRandRange(0.95f, 1.05f));
	}
}

void AActionBossCharacter::Multicast_PlayParriedRecoil_Implementation(float DamageShown, float PostureShown, bool bWasDeflect)
{
	const FVector PopupLoc = GetActorLocation() + FVector(0.f, 0.f, 95.f);
	if (bWasDeflect)
	{
		// Play real Greystone Deflect_InPlace recoil animation when parried!
		if (ParriedMontage && GetMesh() && GetMesh()->GetAnimInstance() && CurrentPhase != EBossActionPhase::PostureBroken)
		{
			GetMesh()->GetAnimInstance()->Montage_Play(ParriedMontage, 1.35f);
		}
		if (PostureShown > 0.5f)
		{
			UActionCombatWidget::SpawnFloatingCombatText(GetWorld(), PopupLoc,
				FString::Printf(TEXT("+%.0f POSTURE"), PostureShown), FLinearColor(1.f, 0.84f, 0.18f), 1.20f);
		}
	}
	else if (DamageShown > 0.5f)
	{
		const bool bCrit = (DamageShown >= 34.f);
		UActionCombatWidget::SpawnFloatingCombatText(GetWorld(), PopupLoc,
			FString::Printf(TEXT("-%.0f%s"), DamageShown, bCrit ? TEXT("!") : TEXT("")),
			bCrit ? FLinearColor(1.f, 0.88f, 0.25f) : FLinearColor(0.96f, 0.96f, 0.98f),
			bCrit ? 1.25f : 1.0f);
	}
}

void AActionBossCharacter::Multicast_PlayPostureBrokenFX_Implementation()
{
	UActionCombatWidget::SpawnFloatingCombatText(GetWorld(), GetActorLocation() + FVector(0.f, 0.f, 120.f),
		TEXT("POSTURE BROKEN!"), FLinearColor(1.f, 0.65f, 0.06f), 1.45f);
	if (HD2DSprite && UActionHD2DSpriteComponent::IsHD2DModeActive())
	{
		HD2DSprite->TriggerJuicePunch(FLinearColor(0.85f, 0.62f, 0.14f), 1.14f, 0.88f);
	}
	if (SparksVFX)
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), SparksVFX, GetActorLocation() + FVector(0.f, 0.f, 35.f), FRotator::ZeroRotator, FVector(2.2f));
	}
	if (GetMesh() && StaggerAnimSequence)
	{
		GetMesh()->PlayAnimation(StaggerAnimSequence, true);
		FTimerHandle RestoreHandle;
		GetWorldTimerManager().SetTimer(RestoreHandle, [this]()
		{
			if (GetMesh() && CurrentPhase != EBossActionPhase::PostureBroken && CurrentPhase != EBossActionPhase::Dead)
			{
				GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
			}
		}, 5.1f, false);
	}
}
