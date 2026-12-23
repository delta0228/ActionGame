#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ActionArenaEnvironment.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UExponentialHeightFogComponent;
class UPostProcessComponent;
class UMaterialInterface;
class UStaticMesh;

/**
 * High-Res Dark-Fantasy Gothic Ruined Cathedral Arena
 * Uses real 4K scanned PBR materials (Wet Cobblestone, Ruined Stone Masonry, Crimson Velvet, Additive Bloom)
 * + High-Poly Nanite 3D scanned props (Gothic Statues, Stone Fire Braziers, Ruined Boulders)
 * + Unbound Cinematic PostProcessVolume (Bloom, Vignette, Filmic Contrast).
 */
UCLASS()
class ACTIONGAME_PROTOTYPE_API AActionArenaEnvironment : public AActor
{
	GENERATED_BODY()

public:
	AActionArenaEnvironment();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:
	void SetupMoodyLevelLighting();
	UStaticMeshComponent* AddArenaMesh(const FName& Name, UStaticMesh* Mesh, const FVector& RelLoc, const FVector& RelScale, const FRotator& RelRot, UMaterialInterface* Material, const FLinearColor* OptionalTint = nullptr, bool bEnableCollision = true);

	UPROPERTY()
	TObjectPtr<USceneComponent> ArenaRoot;

	UPROPERTY()
	TObjectPtr<UExponentialHeightFogComponent> CathedralFog;

	UPROPERTY()
	TObjectPtr<UPostProcessComponent> CinematicPostProcess;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> TorchLights;

	UPROPERTY()
	TArray<float> TorchBaseIntensities;

	// 4K PBR Materials generated via UE 5.9 Editor Python Automation
	UPROPERTY()
	TObjectPtr<UMaterialInterface> MatGothicFloor4K;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> MatGothicPillar4K;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> MatCrimsonVelvet2K;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> MatEmissiveVFX;

	// High-Poly Nanite 3D Scanned Meshes
	UPROPERTY()
	TObjectPtr<UStaticMesh> MeshGothicStatue;

	UPROPERTY()
	TObjectPtr<UStaticMesh> MeshStoneBrazier;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> RuinedRockMeshes;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> SphereMesh;
};
