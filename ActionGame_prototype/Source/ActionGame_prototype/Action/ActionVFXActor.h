#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ActionVFXActor.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class UNiagaraSystem;

UENUM(BlueprintType)
enum class EActionVFXKind : uint8
{
	SlashArc,
	DeflectClash,
	RedTelegraph,
	GroundRing,
	HookBeam,
	BladeSmear,
	StoneDebris
};

/**
 * Clean 3D Emissive Combat VFX Actor + Real Niagara Spark Emitter (zero wireframe debug spheres!).
 */
UCLASS()
class ACTIONGAME_PROTOTYPE_API AActionVFXActor : public AActor
{
	GENERATED_BODY()

public:
	AActionVFXActor();

	virtual void Tick(float DeltaTime) override;

	static void SpawnCombatVFX(UWorld* World, const FVector& Location, const FRotator& Rotation, EActionVFXKind Kind, const FLinearColor& Color, float Duration, float MaxScale, bool bSpawnNiagaraSparks = false);

protected:
	void InitVFX(EActionVFXKind InKind, const FLinearColor& Color, float InDuration, float InMaxScale, bool bSpawnNiagaraSparks);

	UPROPERTY()
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> PrimaryMesh;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> SecondaryMesh;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> FlashLight;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> PrimaryMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> SecondaryMID;

	UPROPERTY()
	TObjectPtr<UNiagaraSystem> SparkNiagara;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> DebrisMeshes;

	TArray<FVector> DebrisVelocities;

	EActionVFXKind VFXKind = EActionVFXKind::DeflectClash;
	float Elapsed = 0.f;
	float LifeDuration = 0.25f;
	float TargetScale = 1.f;
	float InitialLightIntensity = 0.f;
};
