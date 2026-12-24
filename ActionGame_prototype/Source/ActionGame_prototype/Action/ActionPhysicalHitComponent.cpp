#include "Action/ActionPhysicalHitComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "PhysicsEngine/PhysicalAnimationComponent.h"

UActionPhysicalHitComponent::UActionPhysicalHitComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UActionPhysicalHitComponent::InitializeForMesh(USkeletalMeshComponent* InMesh, FName InSpineRootBone)
{
	if (!InMesh || !GetOwner()) return;

	TargetMesh = InMesh;
	SpineRootBone = InSpineRootBone;

	// Verify bone & physics asset exist (handles both Paragon & Manny/Quinn rigs safely)
	if (!TargetMesh->GetPhysicsAsset())
	{
		bPhysicsReady = false;
		return;
	}
	if (TargetMesh->GetBoneIndex(SpineRootBone) == INDEX_NONE)
	{
		if (TargetMesh->GetBoneIndex(TEXT("spine_02")) != INDEX_NONE)
		{
			SpineRootBone = TEXT("spine_02");
		}
		else
		{
			bPhysicsReady = false;
			return;
		}
	}

	if (!PhysAnimComp)
	{
		PhysAnimComp = NewObject<UPhysicalAnimationComponent>(GetOwner(), TEXT("ActionPhysAnimComp"));
		PhysAnimComp->RegisterComponent();
	}

	PhysAnimComp->SetSkeletalMeshComponent(TargetMesh);

	FPhysicalAnimationData PhysData;
	PhysData.bIsLocalSimulation = true;
	PhysData.OrientationStrength = 900.f;
	PhysData.AngularVelocityStrength = 120.f;
	PhysData.PositionStrength = 500.f;
	PhysData.VelocityStrength = 80.f;
	PhysData.MaxLinearForce = 0.f;
	PhysData.MaxAngularForce = 0.f;
	PhysAnimComp->ApplyPhysicalAnimationSettingsBelow(SpineRootBone, PhysData, false);

	bPhysicsReady = true;
}

void UActionPhysicalHitComponent::TriggerHitRecoil(const FVector& HitDirection, float ImpulseStrength, float PeakBlendWeight, float DecayDuration)
{
	if (!bPhysicsReady || !TargetMesh || !PhysAnimComp) return;

	PeakWeight = FMath::Clamp(PeakBlendWeight, 0.12f, 0.65f);
	RecoilDuration = FMath::Clamp(DecayDuration, 0.12f, 0.55f);
	RecoilElapsed = 0.f;
	CurrentBlendWeight = PeakWeight;
	bRecoilActive = true;

	TargetMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	TargetMesh->SetAllBodiesBelowSimulatePhysics(SpineRootBone, true, false);
	TargetMesh->SetAllBodiesBelowPhysicsBlendWeight(SpineRootBone, CurrentBlendWeight, false, false);

	const FVector Dir = HitDirection.IsNearlyZero() ? -GetOwner()->GetActorForwardVector() : HitDirection.GetSafeNormal();
	TargetMesh->AddImpulse(Dir * ImpulseStrength + FVector(0.f, 0.f, ImpulseStrength * 0.25f), SpineRootBone, true);

	SetComponentTickEnabled(true);
}

void UActionPhysicalHitComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bRecoilActive || !TargetMesh)
	{
		SetComponentTickEnabled(false);
		return;
	}

	RecoilElapsed += DeltaTime;
	const float Alpha = FMath::Clamp(RecoilElapsed / RecoilDuration, 0.f, 1.f);
	CurrentBlendWeight = FMath::Lerp(PeakWeight, 0.f, Alpha * Alpha);

	if (Alpha >= 1.f)
	{
		TargetMesh->SetAllBodiesBelowPhysicsBlendWeight(SpineRootBone, 0.f, false, false);
		TargetMesh->SetAllBodiesBelowSimulatePhysics(SpineRootBone, false, false);
		bRecoilActive = false;
		SetComponentTickEnabled(false);
	}
	else
	{
		TargetMesh->SetAllBodiesBelowPhysicsBlendWeight(SpineRootBone, CurrentBlendWeight, false, false);
	}
}
