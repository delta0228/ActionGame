#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ActionProjectile.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

/**
 * M4 Deflectable Enemy Projectile (Blackiron Crossbowman Bolt & Abyssal High Priest Dark Orb).
 * Supports Sekiro-style Perfect Deflect reflection: deflecting reverses the bolt at 1.55x speed
 * directly back into the shooter for heavy HP & Posture damage!
 */
UCLASS()
class ACTIONGAME_PROTOTYPE_API AActionProjectile : public AActor
{
	GENERATED_BODY()

public:
	AActionProjectile();

	virtual void Tick(float DeltaTime) override;

	void InitProjectile(AActor* InShooter, const FVector& InDirection, float InSpeed, float InHealthDamage, float InPostureDamage, bool bInUnblockable, const FLinearColor& InColor);

protected:
	UPROPERTY()
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> BoltMesh;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> BoltLight;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BoltMID;

	TWeakObjectPtr<AActor> OriginalShooter;
	FVector MoveDirection = FVector::ForwardVector;
	float MoveSpeed = 960.f;
	float HealthDamage = 18.f;
	float PostureDamage = 20.f;
	bool bUnblockable = false;
	bool bReflected = false;
};
