#include "Action/ActionEnemyCharacter.h"
#include "Action/ActionAbilitySystemComponent.h"
#include "Action/ActionAttributeSet.h"
#include "Action/ActionGameplayTags.h"
#include "Action/ActionPhysicalHitComponent.h"
#include "Action/ActionProjectile.h"
#include "Action/ActionVFXActor.h"
#include "ActionGame_prototypeCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Particles/ParticleSystem.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AActionEnemyCharacter::AActionEnemyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);

	GetCapsuleComponent()->InitCapsuleSize(44.f, 96.f);
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->MaxWalkSpeed = 310.f;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);

	AbilitySystemComponent = CreateDefaultSubobject<UActionAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);

	AttributeSet = CreateDefaultSubobject<UActionAttributeSet>(TEXT("AttributeSet"));
	PhysicalHitComp = CreateDefaultSubobject<UActionPhysicalHitComponent>(TEXT("PhysicalHitComp"));

	TelegraphLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("TelegraphLight"));
	TelegraphLight->SetupAttachment(RootComponent);
	TelegraphLight->SetRelativeLocation(FVector(25.f, 0.f, 55.f));
	TelegraphLight->SetIntensity(0.f);
	TelegraphLight->SetAttenuationRadius(320.f);

	static ConstructorHelpers::FObjectFinder<UParticleSystem> SparkFX(TEXT("/Game/ParagonGreystone/FX/Particles/Greystone/Abilities/Primary/FX/P_Greystone_Primary_Sparks.P_Greystone_Primary_Sparks"));
	if (SparkFX.Succeeded()) SparksVFX = SparkFX.Object;
}

UAbilitySystemComponent* AActionEnemyCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AActionEnemyCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AActionEnemyCharacter, bPostureBroken);
	DOREPLIFETIME(AActionEnemyCharacter, bDead);
}

void AActionEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
	}

	ConfigureArchetype(Archetype);
}

void AActionEnemyCharacter::ConfigureArchetype(EActionEnemyArchetype InArchetype)
{
	Archetype = InArchetype;

	if (Archetype == EActionEnemyArchetype::RottenShieldbearer)
	{
		DisplayName = FText::FromString(TEXT("ROTTEN SHIELDBEARER"));
		SetActorScale3D(FVector(0.96f, 0.96f, 0.96f));
		PreferredRange = 225.f;
		WindUpDuration = 0.72f;
		HealthDamageVal = 18.f;
		PostureDamageVal = 18.f;
		GetCharacterMovement()->MaxWalkSpeed = 295.f;

		if (USkeletalMesh* Skel = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/ParagonGreystone/Characters/Heroes/Greystone/Skins/Dragonlord/Meshes/Greystone_Dragonlord.Greystone_Dragonlord")))
		{
			GetMesh()->SetSkeletalMesh(Skel);
			GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -96.f));
			GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
		}
		if (UClass* AnimCls = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/ParagonGreystone/Characters/Heroes/Greystone/Greystone_AnimBlueprint.Greystone_AnimBlueprint_C")))
		{
			GetMesh()->SetAnimInstanceClass(AnimCls);
		}
		MeleeAttackMontage = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Attack_PrimaryA_Montage.Attack_PrimaryA_Montage"));
		StaggerSequence = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Stun_Idle.Stun_Idle"));
		DeathSequence = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Death.Death"));

		if (HasAuthority() && AttributeSet)
		{
			AttributeSet->InitMaxHealth(180.f);
			AttributeSet->InitHealth(180.f);
			AttributeSet->InitMaxPosture(60.f);
			AttributeSet->InitPosture(0.f);
		}
	}
	else // BlackironCrossbowman
	{
		DisplayName = FText::FromString(TEXT("BLACKIRON CROSSBOWMAN"));
		SetActorScale3D(FVector(0.92f, 0.92f, 0.92f));
		PreferredRange = 760.f;
		WindUpDuration = 0.65f;
		HealthDamageVal = 16.f;
		PostureDamageVal = 16.f;
		GetCharacterMovement()->MaxWalkSpeed = 330.f;

		if (USkeletalMesh* Skel = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/ParagonKwang/Characters/Heroes/Kwang/Meshes/KwangRosewood.KwangRosewood")))
		{
			GetMesh()->SetSkeletalMesh(Skel);
			GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -96.f));
			GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
		}
		if (UClass* AnimCls = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/ParagonKwang/Characters/Heroes/Kwang/Animations/Kwang_AnimBlueprint.Kwang_AnimBlueprint_C")))
		{
			GetMesh()->SetAnimInstanceClass(AnimCls);
		}
		MeleeAttackMontage = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/ParagonKwang/Characters/Heroes/Kwang/Animations/PrimaryAttack_A_Slow_Montage.PrimaryAttack_A_Slow_Montage"));

		if (HasAuthority() && AttributeSet)
		{
			AttributeSet->InitMaxHealth(130.f);
			AttributeSet->InitHealth(130.f);
			AttributeSet->InitMaxPosture(50.f);
			AttributeSet->InitPosture(0.f);
		}
	}

	if (PhysicalHitComp && GetMesh())
	{
		PhysicalHitComp->InitializeForMesh(GetMesh(), TEXT("spine_01"));
	}
}

void AActionEnemyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (TelegraphLight)
	{
		if (bPostureBroken)
		{
			TelegraphLight->SetLightColor(FLinearColor(1.f, 0.78f, 0.12f));
			TelegraphLight->SetIntensity(14000.f);
		}
		else if (bAttacking)
		{
			TelegraphLight->SetLightColor(Archetype == EActionEnemyArchetype::BlackironCrossbowman ? FLinearColor(0.85f, 0.20f, 1.f) : FLinearColor(1.f, 0.80f, 0.35f));
			TelegraphLight->SetIntensity(12000.f);
		}
		else
		{
			TelegraphLight->SetIntensity(FMath::FInterpTo(TelegraphLight->Intensity, 0.f, DeltaTime, 10.f));
		}
	}

	if (!HasAuthority() || bDead || bPostureBroken)
	{
		return;
	}

	UpdateEnemyAI(DeltaTime);
}

AActionGame_prototypeCharacter* AActionEnemyCharacter::FindNearestLivingPlayer() const
{
	AActionGame_prototypeCharacter* Best = nullptr;
	float BestDistSq = FLT_MAX;
	TArray<AActor*> Players;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionGame_prototypeCharacter::StaticClass(), Players);
	for (AActor* A : Players)
	{
		if (AActionGame_prototypeCharacter* P = Cast<AActionGame_prototypeCharacter>(A))
		{
			if (!P->IsDowned())
			{
				const float D = FVector::DistSquared(GetActorLocation(), P->GetActorLocation());
				if (D < BestDistSq) { BestDistSq = D; Best = P; }
			}
		}
	}
	return Best;
}

void AActionEnemyCharacter::UpdateEnemyAI(float DeltaTime)
{
	if (bAttacking) return;

	AActionGame_prototypeCharacter* Target = FindNearestLivingPlayer();
	if (!Target) return;

	FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	ToTarget.Z = 0.f;
	const float Dist = ToTarget.Size();
	if (Dist > 1800.f) return;

	if (Dist > 10.f)
	{
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.f, ToTarget.Rotation().Yaw, 0.f), DeltaTime, 7.f));
	}

	AttackCooldown -= DeltaTime;

	if (Archetype == EActionEnemyArchetype::RottenShieldbearer)
	{
		if (Dist > PreferredRange)
		{
			AddMovementInput(ToTarget.GetSafeNormal(), 1.f);
		}
		else if (AttackCooldown <= 0.f)
		{
			StartEnemyAttack(Target);
		}
	}
	else // BlackironCrossbowman maintains ranged distance and fires deflectable bolts
	{
		if (Dist > PreferredRange)
		{
			AddMovementInput(ToTarget.GetSafeNormal(), 1.f);
		}
		else if (Dist < 360.f)
		{
			AddMovementInput(-ToTarget.GetSafeNormal(), 0.7f);
		}

		if (Dist <= PreferredRange + 140.f && AttackCooldown <= 0.f)
		{
			StartEnemyAttack(Target);
		}
	}
}

void AActionEnemyCharacter::StartEnemyAttack(AActionGame_prototypeCharacter* Target)
{
	bAttacking = true;
	if (UAnimInstance* AI = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		if (MeleeAttackMontage)
		{
			AI->Montage_Play(MeleeAttackMontage, 0.65f);
		}
	}

	GetWorldTimerManager().SetTimer(AttackTimerHandle, this, &AActionEnemyCharacter::ResolveEnemyStrike, WindUpDuration, false);
}

void AActionEnemyCharacter::ResolveEnemyStrike()
{
	if (!HasAuthority() || bDead || bPostureBroken)
	{
		bAttacking = false;
		return;
	}

	const FVector Origin = GetActorLocation();
	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();

	if (Archetype == EActionEnemyArchetype::BlackironCrossbowman)
	{
		// Fire glowing deflectable crossbow bolt!
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AActionProjectile* Bolt = GetWorld()->SpawnActor<AActionProjectile>(AActionProjectile::StaticClass(), Origin + Forward * 65.f + FVector(0.f, 0.f, 25.f), Forward.Rotation(), Params))
		{
			Bolt->InitProjectile(this, Forward, 980.f, HealthDamageVal, PostureDamageVal, false, FLinearColor(0.85f, 0.25f, 1.f));
		}
		AttackCooldown = 2.25f;
	}
	else
	{
		// Melee Shieldbearer strike (deflectable!)
		AActionVFXActor::SpawnCombatVFX(GetWorld(), Origin + FVector(0.f, 0.f, 25.f), Forward.Rotation(), EActionVFXKind::BladeSmear, FLinearColor(0.95f, 0.85f, 0.50f), 0.14f, 0.9f, false);
		TArray<AActor*> Players;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionGame_prototypeCharacter::StaticClass(), Players);
		for (AActor* A : Players)
		{
			AActionGame_prototypeCharacter* P = Cast<AActionGame_prototypeCharacter>(A);
			if (!P || P->IsDowned()) continue;
			FVector ToP = P->GetActorLocation() - Origin;
			ToP.Z = 0.f;
			if (ToP.Size() <= 250.f && FVector::DotProduct(Forward, ToP.GetSafeNormal()) >= 0.2f)
			{
				const bool bDeflected = P->Server_ReceiveEnemyAttack(this, HealthDamageVal, PostureDamageVal, false);
				if (bDeflected)
				{
					Server_ApplyCombatHit(P, 0.f, 32.f, true); // 2 parries -> Groggy!
				}
			}
		}
		AttackCooldown = 1.65f;
	}

	GetWorldTimerManager().SetTimer(AttackTimerHandle, [this]() { bAttacking = false; }, 0.45f, false);
}

void AActionEnemyCharacter::Server_ApplyCombatHit(AActor* Attacker, float HealthDamage, float PostureDamage, bool bIsDeflectCounter)
{
	if (!HasAuthority() || bDead || !AttributeSet) return;

	// Extra +25% damage if marked by Covenant Priest's Debuff.SoulMark!
	const float MarkMult = (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(ActionGameplayTags::Debuff_SoulMark)) ? 1.25f : 1.0f;
	const float NewHP = FMath::Clamp(AttributeSet->GetHealth() - HealthDamage * MarkMult, 0.f, AttributeSet->GetMaxHealth());
	AttributeSet->SetHealth(NewHP);

	if (PhysicalHitComp)
	{
		const FVector RecoilDir = Attacker ? (GetActorLocation() - Attacker->GetActorLocation()).GetSafeNormal2D() : -GetActorForwardVector();
		PhysicalHitComp->TriggerHitRecoil(RecoilDir, bIsDeflectCounter ? 2000.f : 1300.f, 0.45f, 0.24f);
	}

	if (!bPostureBroken)
	{
		const float NewPosture = FMath::Clamp(AttributeSet->GetPosture() + PostureDamage, 0.f, AttributeSet->GetMaxPosture());
		AttributeSet->SetPosture(NewPosture);
		if (NewPosture >= AttributeSet->GetMaxPosture())
		{
			EnterPostureBroken();
		}
	}

	if (NewHP <= 0.f)
	{
		HandleDeath();
	}
}

void AActionEnemyCharacter::EnterPostureBroken()
{
	bPostureBroken = true;
	bAttacking = false;
	GetWorldTimerManager().ClearTimer(AttackTimerHandle);

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->AddLooseGameplayTag(ActionGameplayTags::State_PostureBroken);
	}
	if (GetMesh() && StaggerSequence)
	{
		GetMesh()->PlayAnimation(StaggerSequence, true);
	}

	GetWorldTimerManager().SetTimer(GroggyTimerHandle, [this]()
	{
		if (HasAuthority() && !bDead && bPostureBroken)
		{
			bPostureBroken = false;
			if (AttributeSet) AttributeSet->SetPosture(AttributeSet->GetMaxPosture() * 0.4f);
			if (AbilitySystemComponent) AbilitySystemComponent->RemoveLooseGameplayTag(ActionGameplayTags::State_PostureBroken);
			if (GetMesh()) GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		}
	}, 4.5f, false);
}

bool AActionEnemyCharacter::Server_ExecuteEnemy(AActionGame_prototypeCharacter* Executor)
{
	if (!HasAuthority() || bDead || !bPostureBroken || !Executor)
	{
		return false;
	}

	if (AttributeSet)
	{
		AttributeSet->SetHealth(0.f);
	}
	HandleDeath();
	return true;
}

void AActionEnemyCharacter::HandleDeath()
{
	if (bDead) return;
	bDead = true;
	bPostureBroken = false;
	bAttacking = false;
	GetWorldTimerManager().ClearAllTimersForObject(this);
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (GetMesh() && DeathSequence)
	{
		GetMesh()->PlayAnimation(DeathSequence, false);
	}
	else
	{
		SetActorHiddenInGame(true);
	}

	OnEnemyDefeated.Broadcast(this);
	SetLifeSpan(4.0f);
}
