#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ActionPhysicalHitComponent.generated.h"

class USkeletalMeshComponent;
class UPhysicalAnimationComponent;

/**
 * M3 Look-Dev & Physics Polishing Component (Docs/03_Art_Anim/ART_DIRECTION.md).
 * Drives upper-body UE5 Physical Animation hit/parry recoil below spine_01
 * with smooth blend-weight decay back to 0.0 so locomotion & montages stay 100% crisp.
 */
UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class ACTIONGAME_PROTOTYPE_API UActionPhysicalHitComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UActionPhysicalHitComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Binds UE5 UPhysicalAnimationComponent to the target skeletal mesh's upper body. */
	void InitializeForMesh(USkeletalMeshComponent* InMesh, FName InSpineRootBone = TEXT("spine_01"));

	/** Applies physical upper-body recoil impulse on hit or perfect deflect parry. */
	UFUNCTION(BlueprintCallable, Category = "Combat|Physics")
	void TriggerHitRecoil(const FVector& HitDirection, float ImpulseStrength = 1800.f, float PeakBlendWeight = 0.42f, float DecayDuration = 0.26f);

protected:
	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> TargetMesh;

	UPROPERTY()
	TObjectPtr<UPhysicalAnimationComponent> PhysAnimComp;

	FName SpineRootBone = TEXT("spine_01");
	bool bPhysicsReady = false;
	bool bRecoilActive = false;
	float CurrentBlendWeight = 0.f;
	float PeakWeight = 0.42f;
	float RecoilElapsed = 0.f;
	float RecoilDuration = 0.26f;
};
