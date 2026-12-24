#include "Action/ActionHD2DSpriteComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

UActionHD2DSpriteComponent::UActionHD2DSpriteComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

bool UActionHD2DSpriteComponent::IsHD2DModeActive()
{
	return FParse::Param(FCommandLine::Get(), TEXT("HD2DMode"));
}

void UActionHD2DSpriteComponent::InitializeHD2D(
	USkeletalMeshComponent* InTargetMesh,
	int32 InPixelResolution,
	float InOrthoWidth,
	float InSpriteWorldSize,
	float InCenterZOffset,
	float InCaptureFPS,
	float InSpriteGain)
{
	if (bInitialized || !InTargetMesh || !GetOwner())
	{
		return;
	}

	SourceMesh = InTargetMesh;
	PixelResolution = FMath::Clamp(InPixelResolution, 48, 160);
	OrthoWidth = InOrthoWidth;
	SpriteWorldSize = InSpriteWorldSize;
	CenterZOffset = InCenterZOffset;
	CaptureInterval = 1.f / FMath::Clamp(InCaptureFPS, 6.f, 24.f);

	// Hide 3D skeletal mesh from the main camera, keep it visible ONLY to our pixel SceneCapture2D,
	// and ensure skeletal animations + cloth + death collapse keep refreshing bones every frame!
	SourceMesh->SetVisibleInSceneCaptureOnly(true);
	SourceMesh->SetCastShadow(false);
	SourceMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	// Create crisp low-res Nearest-Neighbor HDR RenderTarget (RGB = SceneColor, A = InvOpacity)
	SpriteRT = NewObject<UTextureRenderTarget2D>(this, TEXT("HD2D_SpriteRT"));
	SpriteRT->RenderTargetFormat = RTF_RGBA16f;
	SpriteRT->ClearColor = FLinearColor(0.f, 0.f, 0.f, 1.f);
	SpriteRT->bAutoGenerateMips = false;
	SpriteRT->Filter = TF_Nearest;
	SpriteRT->AddressX = TA_Clamp;
	SpriteRT->AddressY = TA_Clamp;
	SpriteRT->InitCustomFormat(PixelResolution, PixelResolution, PF_FloatRGBA, false);
	SpriteRT->UpdateResourceImmediate(true);

	// Create Orthographic SceneCapture2D that ONLY renders this character's mesh (clean alpha cutout!)
	SpriteCapture = NewObject<USceneCaptureComponent2D>(GetOwner(), TEXT("HD2D_SpriteCapture"));
	SpriteCapture->SetupAttachment(this);
	SpriteCapture->ProjectionType = ECameraProjectionMode::Orthographic;
	SpriteCapture->OrthoWidth = OrthoWidth;
	SpriteCapture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	SpriteCapture->ShowOnlyComponents.Add(SourceMesh);
	SpriteCapture->CaptureSource = ESceneCaptureSource::SCS_SceneColorHDR;
	SpriteCapture->TextureTarget = SpriteRT;
	SpriteCapture->bCaptureEveryFrame = false;
	SpriteCapture->bCaptureOnMovement = false;
	SpriteCapture->bAlwaysPersistRenderingState = false;

	// Strip fog, AA, bloom, and motion blur inside the pixel sprite capture so edges are 100% razor sharp
	SpriteCapture->ShowFlags.SetFog(false);
	SpriteCapture->ShowFlags.SetAtmosphere(false);
	SpriteCapture->ShowFlags.SetVolumetricFog(false);
	SpriteCapture->ShowFlags.SetAntiAliasing(false);
	SpriteCapture->ShowFlags.SetTemporalAA(false);
	SpriteCapture->ShowFlags.SetMotionBlur(false);
	SpriteCapture->ShowFlags.SetBloom(false);
	SpriteCapture->ShowFlags.SetEyeAdaptation(false);
	SpriteCapture->ShowFlags.SetAmbientOcclusion(false);
	SpriteCapture->ShowFlags.SetDynamicShadows(false);
	SpriteCapture->RegisterComponent();

	// Create upright flat 2D billboard plane that casts a real-time 3D pixel silhouette shadow!
	UStaticMesh* PlaneMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	UMaterialInterface* PixelMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HD2D/Materials/M_HD2D_PixelSprite.M_HD2D_PixelSprite"));

	BillboardPlane = NewObject<UStaticMeshComponent>(GetOwner(), TEXT("HD2D_BillboardPlane"));
	BillboardPlane->SetupAttachment(this);
	if (PlaneMesh)
	{
		BillboardPlane->SetStaticMesh(PlaneMesh);
	}
	BillboardPlane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BillboardPlane->SetCastShadow(true);
	BillboardPlane->bCastDynamicShadow = true;
	BillboardPlane->bAffectDistanceFieldLighting = false;
	BillboardPlane->SetUsingAbsoluteRotation(true);
	BillboardPlane->SetUsingAbsoluteScale(true);
	BillboardPlane->RegisterComponent();

	if (PixelMat)
	{
		SpriteMID = UMaterialInstanceDynamic::Create(PixelMat, this);
		if (SpriteMID)
		{
			SpriteMID->SetTextureParameterValue(TEXT("SpriteTex"), SpriteRT);
			SpriteMID->SetScalarParameterValue(TEXT("PixelRes"), static_cast<float>(PixelResolution));
			SpriteMID->SetScalarParameterValue(TEXT("SpriteGain"), InSpriteGain);
			SpriteMID->SetScalarParameterValue(TEXT("ColorSteps"), 14.0f);
			SpriteMID->SetScalarParameterValue(TEXT("EmissiveBoost"), BaseEmissiveBoost);
			SpriteMID->SetVectorParameterValue(TEXT("TintColor"), BaseTint);
			SpriteMID->SetVectorParameterValue(TEXT("OutlineColor"), FLinearColor(0.012f, 0.015f, 0.030f, 1.f));
			SpriteMID->SetVectorParameterValue(TEXT("RimFlashColor"), FLinearColor::Black);
			BillboardPlane->SetMaterial(0, SpriteMID);
		}
	}

	bInitialized = true;
	CaptureAccumulator = CaptureInterval; // Capture immediately on first tick
	SetComponentTickEnabled(true);
}

void UActionHD2DSpriteComponent::SetVisualHighlight(const FLinearColor& InTint, const FLinearColor& InRimFlash, float InEmissiveBoost)
{
	BaseTint = InTint;
	PersistentRim = InRimFlash;
	BaseEmissiveBoost = InEmissiveBoost;
}

void UActionHD2DSpriteComponent::TriggerJuicePunch(const FLinearColor& FlashColor, float ScaleX, float ScaleY)
{
	TransientFlash = FlashColor;
	CurrentJuiceScale = FVector2D(ScaleX, ScaleY);
	CaptureAccumulator = CaptureInterval; // Refresh sprite frame immediately on combat impact!
}

void UActionHD2DSpriteComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bInitialized || !BillboardPlane || !SpriteCapture || !GetOwner())
	{
		return;
	}

	// Determine horizontal direction toward active player camera
	FVector ToCamFlat(-0.7071f, 0.7071f, 0.f);
	if (APlayerCameraManager* CamMgr = UGameplayStatics::GetPlayerCameraManager(GetWorld(), 0))
	{
		const FVector CamLoc = CamMgr->GetCameraLocation();
		FVector Diff = CamLoc - GetOwner()->GetActorLocation();
		Diff.Z = 0.f;
		if (!Diff.IsNearlyZero())
		{
			ToCamFlat = Diff.GetSafeNormal();
		}
	}

	// Gentle 10-degree backward tilt so overhead moonlight & torches illuminate the 2D card cleanly
	const FVector CamRight = FVector::CrossProduct(FVector::UpVector, ToCamFlat).GetSafeNormal();
	const FVector BillboardNormal = (ToCamFlat * 0.985f + FVector::UpVector * 0.174f).GetSafeNormal();
	const FVector BillboardUp = FVector::CrossProduct(BillboardNormal, CamRight).GetSafeNormal();

	// BasicShapes/Plane has Normal=+Z, Local +Y = Top (Head), Local -X = Right (verified on live frame!)
	const FMatrix BillboardMat(-CamRight, BillboardUp, BillboardNormal, FVector::ZeroVector);
	const FRotator BillboardRot = BillboardMat.Rotator();

	const FVector WorldCenter = GetOwner()->GetActorLocation() + FVector(0.f, 0.f, CenterZOffset);

	// Decay 2D squash-and-stretch juice back to 1.0
	CurrentJuiceScale.X = FMath::FInterpTo(CurrentJuiceScale.X, 1.f, DeltaTime, 16.f);
	CurrentJuiceScale.Y = FMath::FInterpTo(CurrentJuiceScale.Y, 1.f, DeltaTime, 16.f);

	const float PlaneUnitScale = SpriteWorldSize / 100.f;
	BillboardPlane->SetWorldLocation(WorldCenter);
	BillboardPlane->SetWorldRotation(BillboardRot);
	BillboardPlane->SetWorldScale3D(FVector(PlaneUnitScale * CurrentJuiceScale.X, PlaneUnitScale * CurrentJuiceScale.Y, 1.f));

	// Decay transient hit/deflect flash
	TransientFlash = FMath::CInterpTo(TransientFlash, FLinearColor::Black, DeltaTime, 14.f);
	if (SpriteMID)
	{
		SpriteMID->SetVectorParameterValue(TEXT("TintColor"), BaseTint);
		SpriteMID->SetScalarParameterValue(TEXT("EmissiveBoost"), BaseEmissiveBoost);
		SpriteMID->SetVectorParameterValue(TEXT("RimFlashColor"), PersistentRim + TransientFlash);
	}

	// Position Orthographic SceneCapture2D looking from the camera's side directly at the character
	const FVector CapturePos = WorldCenter + ToCamFlat * 420.f + FVector(0.f, 0.f, 52.f);
	const FRotator CaptureRot = (WorldCenter - CapturePos).Rotation();
	SpriteCapture->SetWorldLocationAndRotation(CapturePos, CaptureRot);

	// Stepped retro pixel-art framerate (~11 FPS) for authentic crisp HD-2D sprite feel!
	CaptureAccumulator += DeltaTime;
	if (CaptureAccumulator >= CaptureInterval)
	{
		CaptureAccumulator = 0.f;
		SpriteCapture->CaptureScene();
	}
}
