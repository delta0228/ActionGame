#include "Action/ActionProjectile.h"
#include "Action/ActionEnemyCharacter.h"
#include "Action/ActionBossCharacter.h"
#include "Action/ActionVFXActor.h"
#include "ActionGame_prototypeCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"

AActionProjectile::AActionProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	RootComponent = RootScene;

	BoltMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoltMesh"));
	BoltMesh->SetupAttachment(RootScene);
	BoltMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BoltMesh->SetCastShadow(false);

	BoltLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BoltLight"));
	BoltLight->SetupAttachment(RootScene);
	BoltLight->SetAttenuationRadius(320.f);
	BoltLight->SetIntensity(18000.f);
	BoltLight->SetCastShadows(false);
}

void AActionProjectile::InitProjectile(AActor* InShooter, const FVector& InDirection, float InSpeed, float InHealthDamage, float InPostureDamage, bool bInUnblockable, const FLinearColor& InColor)
{
	OriginalShooter = InShooter;
	MoveDirection = InDirection.GetSafeNormal2D();
	MoveSpeed = InSpeed;
	HealthDamage = InHealthDamage;
	PostureDamage = InPostureDamage;
	bUnblockable = bInUnblockable;
	bReflected = false;

	SetActorRotation(MoveDirection.Rotation());

	if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
	{
		BoltMesh->SetStaticMesh(Cube);
		BoltMesh->SetRelativeScale3D(FVector(0.95f, 0.12f, 0.12f));
	}
	if (UMaterialInterface* EmissiveMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HighResArt/Materials/M_EmissiveVFX.M_EmissiveVFX")))
	{
		BoltMID = UMaterialInstanceDynamic::Create(EmissiveMat, this);
		if (BoltMID)
		{
			BoltMID->SetVectorParameterValue(TEXT("EmissiveColor"), InColor * 5.5f);
			BoltMID->SetScalarParameterValue(TEXT("Opacity"), 0.85f);
			BoltMesh->SetMaterial(0, BoltMID);
		}
	}
	if (BoltLight)
	{
		BoltLight->SetLightColor(InColor);
	}

	SetLifeSpan(4.0f);
}

void AActionProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const FVector NewLoc = GetActorLocation() + MoveDirection * (MoveSpeed * DeltaTime);
	SetActorLocation(NewLoc);

	if (!HasAuthority())
	{
		return;
	}

	if (!bReflected)
	{
		// Check contact with living players
		TArray<AActor*> Players;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionGame_prototypeCharacter::StaticClass(), Players);
		for (AActor* A : Players)
		{
			AActionGame_prototypeCharacter* Player = Cast<AActionGame_prototypeCharacter>(A);
			if (!Player || Player->IsDowned()) continue;

			if (FVector::Dist2D(NewLoc, Player->GetActorLocation()) <= 95.f)
			{
				const bool bDeflected = Player->Server_ReceiveEnemyAttack(OriginalShooter.Get() ? OriginalShooter.Get() : this, HealthDamage, PostureDamage, bUnblockable);
				if (bDeflected && !bUnblockable)
				{
					// SEKIRO PROJECTILE REFLECTION! Reverse bolt at 1.55x speed straight back at shooter!
					bReflected = true;
					MoveSpeed *= 1.55f;
					if (OriginalShooter.IsValid())
					{
						MoveDirection = (OriginalShooter->GetActorLocation() - NewLoc).GetSafeNormal2D();
					}
					else
					{
						MoveDirection = -MoveDirection;
					}
					SetActorRotation(MoveDirection.Rotation());
					if (BoltMID)
					{
						BoltMID->SetVectorParameterValue(TEXT("EmissiveColor"), FLinearColor(1.f, 0.82f, 0.15f) * 8.f);
					}
					if (BoltLight)
					{
						BoltLight->SetLightColor(FLinearColor(1.f, 0.82f, 0.15f));
						BoltLight->SetIntensity(36000.f);
					}
					AActionVFXActor::SpawnCombatVFX(GetWorld(), NewLoc, MoveDirection.Rotation(), EActionVFXKind::DeflectClash, FLinearColor(1.f, 0.82f, 0.15f), 0.22f, 1.1f, false);
					return;
				}

				Destroy();
				return;
			}
		}
	}
	else
	{
		// Reflected golden bolt flies back into enemy or boss for heavy HP & Posture break!
		if (AActor* Shooter = OriginalShooter.Get())
		{
			if (FVector::Dist2D(NewLoc, Shooter->GetActorLocation()) <= 110.f)
			{
				if (AActionEnemyCharacter* Enemy = Cast<AActionEnemyCharacter>(Shooter))
				{
					Enemy->Server_ApplyCombatHit(this, HealthDamage * 2.5f, 65.f, true);
				}
				else if (AActionBossCharacter* Boss = Cast<AActionBossCharacter>(Shooter))
				{
					Boss->Server_ApplyCombatHit(this, HealthDamage * 2.5f, 32.f, true);
				}
				AActionVFXActor::SpawnCombatVFX(GetWorld(), NewLoc, MoveDirection.Rotation(), EActionVFXKind::DeflectClash, FLinearColor(1.f, 0.85f, 0.2f), 0.28f, 1.4f, true);
				Destroy();
				return;
			}
		}
	}
}
