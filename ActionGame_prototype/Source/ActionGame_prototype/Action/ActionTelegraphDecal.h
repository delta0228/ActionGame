#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ActionTelegraphDecal.generated.h"

class UDecalComponent;
class UMaterialInstanceDynamic;

UENUM(BlueprintType)
enum class EActionTelegraphShape : uint8
{
	RadialCircle,
	LinearCorridor
};

/**
 * Netherworld Covenant / Hades style Filling Ground Telegraph Decal Actor.
 * Projects cleanly onto the stone floor and smoothly fills from 0% -> 100%
 * in exact sync with Boss windup duration, flashing bright on the exact parry/dodge frame!
 */
UCLASS()
class ACTIONGAME_PROTOTYPE_API AActionTelegraphDecal : public AActor
{
	GENERATED_BODY()

public:
	AActionTelegraphDecal();

	virtual void Tick(float DeltaTime) override;

	static AActionTelegraphDecal* SpawnTelegraph(
		UWorld* World,
		const FVector& Location,
		const FRotator& Rotation,
		EActionTelegraphShape Shape,
		const FVector& Extent,
		const FLinearColor& Color,
		float FillDuration,
		AActor* OptionalFollowActor = nullptr
	);

protected:
	void InitDecal(EActionTelegraphShape Shape, const FVector& Extent, const FLinearColor& Color, float FillDuration, AActor* OptionalFollowActor);

	UPROPERTY()
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY()
	TObjectPtr<UDecalComponent> TelegraphDecal;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> DecalMID;

	TWeakObjectPtr<AActor> FollowActor;
	FVector FollowLocalOffset = FVector::ZeroVector;
	float Elapsed = 0.f;
	float TotalFillDuration = 0.70f;
	float HoldFadeDuration = 0.16f;
};
