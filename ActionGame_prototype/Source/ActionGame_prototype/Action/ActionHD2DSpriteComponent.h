#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "ActionHD2DSpriteComponent.generated.h"

class USkeletalMeshComponent;
class UStaticMeshComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UMaterialInstanceDynamic;

/**
 * Real-Time UE 5.9 HD-2D Pixel-Art Billboard Component (enabled via -HD2DMode).
 * Captures the character's animated skeletal mesh into a low-res nearest-neighbor
 * RenderTarget at stepped retro FPS (10-12 FPS), applies a crisp 1px dark outline
 * + 32-bit color quantization, and renders it onto a camera-facing upright 2D card
 * that casts a real-time 3D pixel silhouette shadow onto the 4K gothic cathedral floor.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ACTIONGAME_PROTOTYPE_API UActionHD2DSpriteComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UActionHD2DSpriteComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Returns true when the game was launched with -HD2DMode. */
	static bool IsHD2DModeActive();

	/** Activates HD-2D pixel billboard rendering for the given animated skeletal mesh. */
	void InitializeHD2D(
		USkeletalMeshComponent* InTargetMesh,
		int32 InPixelResolution = 84,
		float InOrthoWidth = 260.f,
		float InSpriteWorldSize = 240.f,
		float InCenterZOffset = 10.f,
		float InCaptureFPS = 11.f,
		float InSpriteGain = 2.6f
	);

	/** Dynamic pixel-art tint & rim flash (crimson on Red Thrust, gold on Deflect/Stagger, cyan on QuickStep). */
	void SetVisualHighlight(const FLinearColor& InTint, const FLinearColor& InRimFlash, float InEmissiveBoost = 0.60f);

	/** Brief squash-and-stretch punch for crisp 2D combat juice (parry / slash / hit). */
	void TriggerJuicePunch(const FLinearColor& FlashColor, float ScaleX = 1.14f, float ScaleY = 0.90f);

protected:
	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> SourceMesh;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> BillboardPlane;

	UPROPERTY()
	TObjectPtr<USceneCaptureComponent2D> SpriteCapture;

	UPROPERTY()
	TObjectPtr<UTextureRenderTarget2D> SpriteRT;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> SpriteMID;

	bool bInitialized = false;
	int32 PixelResolution = 84;
	float OrthoWidth = 260.f;
	float SpriteWorldSize = 240.f;
	float CenterZOffset = 10.f;
	float CaptureInterval = 0.09f;
	float CaptureAccumulator = 0.f;

	FLinearColor BaseTint = FLinearColor::White;
	FLinearColor PersistentRim = FLinearColor::Black;
	FLinearColor TransientFlash = FLinearColor::Black;
	float BaseEmissiveBoost = 0.60f;
	FVector2D CurrentJuiceScale = FVector2D(1.f, 1.f);
};
